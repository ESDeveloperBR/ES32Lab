#include <Arduino.h>
#include <stdlib.h>
#include "ES_PCF8574.h"

// Measured allowance for one 100 kHz I2C transfer and worker wakeup.
// Margem de uma escrita a 100 kHz com o despertar da tarefa na ES32Lab.
static constexpr uint32_t servoGuardUs = 340;
/**
 * Constructor of the ES_PCF8574 class.
 * |
 * Construtor da classe ES_PCF8574
 * @param address The address of the PCF8574 in the I2C communication protocol. Initializes an instance of the ES_PCF8574 class with the provided PCF8574 address. | Endereço do PCF8574 no protocolo de comunicação I2C. Inicializa uma instância da classe ES_PCF8574 com o endereço do PCF8574 fornecido.
 */
ES_PCF8574::ES_PCF8574(uint8_t address) {
  _address = address;
}

//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< scanI2CDevices >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Scans and returns all I2C device addresses connected to the I2C bus.
 * |
 * Varre e retorna todos os endereços de dispositivos I2C conectados ao barramento I2C.
 * @return A String containing all detected I2C addresses in hexadecimal format. If no devices are found, returns an empty String (""). | Uma String contendo todos os endereços I2C detectados em formato hexadecimal. Se nenhum dispositivo for encontrado, retorna uma String vazia ("").
 */
String ES_PCF8574::scanI2C() {
  // Probe the bus without changing the configured device. | Não altera o expansor em uso.
  String result;
  if (!_isI2CInitialized && !Wire.begin()) return result;
  for (uint8_t address = 1; address < 127; ++address) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() != 0) continue;
    if (result.length()) result += ", ";
    result += "0x";
    if (address < 16) result += "0";
    result += String(address, HEX);
  }
  return result;
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< begin | início >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Initializes the I2C communication and configures the PCF8574 with the specified address and optional PWM simulation.
 * |
 * Inicializa a comunicação I2C e configura o PCF8574 com o endereço especificado e simulação PWM opcional.
 * @param address The I2C address of the PCF8574 expander. | Endereço I2C do expansor PCF8574.
 * @param gpioInitLow When true, initializes all GPIOs to LOW (0). When false, initializes all GPIOs to HIGH (1). | Quando o valor for verdadeiro, inicializa todas as GPIOs como LOW (0). Quando falso, inicializa todas as GPIOs como HIGH (1).
 * @param pwmSimulation When true, activates the PWM simulator through the I2C expander. | Quando o valor for verdadeiro, ativa o simulador PWM através do expansor i2C.
 * @return Returns true if the I2C communication was successfully initialized, otherwise returns false. | Retorna true se a comunicação I2C foi iniciada com sucesso, caso contrário, retorna false.
 */
boolean ES_PCF8574::begin(uint8_t address, boolean gpioInitLow, boolean pwmSimulation) {
  // Only unreserved 7-bit targets. | Rejeita endereços reservados ou fora dos 7 bits.
  if (address < 0x08 || address > 0x77) return false;
  _lock();
  // Confirm a stop even on reinitialization. A failed begin must not lose a pending stop.
  // Confirma a parada até no mesmo endereço. Se falhar, mantém a recuperação pendente.
  if (_isI2CInitialized) {
    uint8_t active = 0;
    for (uint8_t pin = 0; pin < 8; ++pin) {
      if (_pwmDutyCycle[pin]) active |= 1U << pin;
    }
    if ((active || _requiresLow) && !_configureLocked(active, 0, 0)) {
      _unlock();
      return false;
    }
  }
  _releaseServos(EX_ALL);
  // Keep legacy mappings at the same address until another function claims a pin.
  // No mesmo endereço o motor antigo ainda pode ser usado se ninguém reassumir o par.
  _motorPins = _driven = 0;
  if (_address != address) _releaseOldPairs(EX_ALL);
  _address = address;
  _value = gpioInitLow ? 0 : 255;
  _btPress = 0;
  _btRelease = 0xFF;
  _retryLow = 0;
  for (unsigned i = 0; i < 8; ++i) {
    _pwmFrequency[i] = 0;
    _pwmDutyCycle[i] = 0;
  }
  _isI2CInitialized = Wire.begin() && _flushPort();
  _requiresLow = !_isI2CInitialized;
  _unlock();
  if (_pwmTask) xTaskNotifyGive(_pwmTask);
  return _isI2CInitialized && (!pwmSimulation || _startPwmTask());
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< _startPwmTask >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Start the worker once, without resetting the port.
 * |
 * Cria a tarefa uma única vez, sem reiniciar as saídas dos outros motores.
 */
bool ES_PCF8574::_startPwmTask() {
  if (_pwmTask) return true;
  _pwmMutex = xSemaphoreCreateMutex();
  if (!_pwmMutex) return false;
  // Notify only. | O temporizador só acorda a tarefa. A tarefa executa as operações I2C.
  esp_timer_create_args_t alarm = {};
  alarm.name = "PCF8574";
  alarm.arg = this;
  alarm.callback = [](void *arg) {
    auto *device = static_cast<ES_PCF8574*>(arg);
    xTaskNotifyGive(device->_pwmTask);
  };
  if (esp_timer_create(&alarm, &_pwmTimer) != ESP_OK) {
    vSemaphoreDelete(_pwmMutex);
    _pwmMutex = nullptr;
    return false;
  }
  const BaseType_t created = xTaskCreatePinnedToCore([](void* parameter) {
    auto *device = static_cast<ES_PCF8574*>(parameter);
    for (;;) {
      ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
      xSemaphoreTake(device->_pwmMutex, portMAX_DELAY);
      // Reschedule after changes. | Uma nova configuração pode antecipar o próximo evento.
      if (esp_timer_is_active(device->_pwmTimer)) esp_timer_stop(device->_pwmTimer);
      const uint32_t wait = device->_servicePwm();
      if (wait != UINT32_MAX && esp_timer_start_once(device->_pwmTimer, wait) != ESP_OK) {
        // Request LOW on timer failure. | Solicita LOW se o temporizador falhar.
        __atomic_fetch_add(&device->_errors, 1U, __ATOMIC_RELAXED);
        device->_cancelFailedPwm();
        // The alarm itself failed. Make up to three synchronous attempts.
        // Sem alarme, tenta LOW até três vezes aqui mesmo. Mantém o bloqueio se falhar.
        while (device->_retryLow) device->_servicePwm();
      }
      xSemaphoreGive(device->_pwmMutex);
    }
  }, "loopPWMSimulation", ES_PCF8574_TASK_PWM_SIM_STACK_DEPTH, this,
     ES_PCF8574_TASK_PWM_SIM_PRIORITY, &_pwmTask, ES_PCF8574_TASK_PWM_SIM_CORE_ID);
  if (created != pdPASS) {
    _pwmTask = nullptr;
    esp_timer_delete(_pwmTimer);
    _pwmTimer = nullptr;
    vSemaphoreDelete(_pwmMutex);
    _pwmMutex = nullptr;
    return false;
  }
  return true;
}
/**
 * Initializes the I2C communication and configures the PCF8574. Returns true if the communication was successfully initialized, otherwise returns false.
 * | 
 * Inicializa a comunicação I2C e configura o PCF8574. Retorna true se a comunicação foi iniciada com sucesso, caso contrário, retorna false.
 * @param gpioInitLow When true, initializes all GPIOs to LOW (0). When false, initializes all GPIOs to HIGH (1). | Quando o valor for verdadeiro, inicializa todas as GPIOs como LOW (0). Quando falso, inicializa todas as GPIOs como HIGH (1).
 * @param pwmSimulation When true, activates the PWM simulator through the I2C expander. | Quando o valor for verdadeiro, ativa o simulador PWM através do expansor i2C.
*/
boolean ES_PCF8574::begin(boolean gpioInitLow, boolean pwmSimulation){
  return begin(_address, gpioInitLow, pwmSimulation);
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< digitalWrite >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Sets the logical value HIGH or LOW for a specific GPIO of PCF8574. | Define o valor lógico HIGH ou LOW para uma GPIO específica do PCF8574.
 * @param pin Number of the GPIO to be changed. | Número da GPIO que será alterada.
 * @param value Logical value to be assigned to the GPIO (true for HIGH, false for LOW). | Valor lógico a ser atribuído à GPIO (true para HIGH, false para LOW).
 */
void ES_PCF8574::digitalWrite(uint8_t pin, boolean value) {
  if (pin >= 8) return;
  _lock();
  if (_attached(pin) || (value && (_driven & (1U<<pin)))) { _unlock(); return; }
  // Transfer ownership of this pin from PWM to digital control.
  // A escrita digital assume apenas este pino e cancela o PWM anterior.
  if (_configureLocked(uint8_t(1U << pin), value ? 100 : 0, 0)) {
    _pwmDutyCycle[pin] = 0;  // Preserve unrelated digital pins on PWM faults. | Preserva as demais saídas digitais.
  }
  _unlock();
}

// Send the complete port byte. | Grava o byte da porta e verifica a confirmação I2C.
bool ES_PCF8574::_flushPort() {
  Wire.beginTransmission(_address);
  const bool queued = Wire.write(_value)==1;
  const bool ok = (Wire.endTransmission()==0) && queued;
  if (!ok) __atomic_fetch_add(&_errors,1U,__ATOMIC_RELAXED);
  return ok;
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< digitalRead >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Reads the logical signal present on a specific GPIO of PCF8574.
 * Returns false on a failed read. Check pwmErrorCount() when LOW and an error must be distinguished.
 * | 
 * Realiza a leitura do sinal lógico presente em uma GPIO específica do PCF8574.
 * Retorna false em caso de falha. Confira pwmErrorCount() para distinguir falha de LOW.
 * 
 * @param pin Number of the GPIO to be read. | Número da GPIO que será lida.
 */
boolean ES_PCF8574::digitalRead(uint8_t pin) {
  if (pin >= 8) return false;
  _lock();
  const int value = _readPin(pin);
  _unlock();
  return value == HIGH;
}


// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< _readPin and _button >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Read one bit without changing the output latch. A missing byte is an error.
 * |
 * Lê um bit sem alterar a saída. Verifica o retorno antes de converter para um byte.
 */
int ES_PCF8574::_readPin(uint8_t pin) {
  if (!_isI2CInitialized) return -1;
  if (Wire.requestFrom(_address, (uint8_t)1) == 1) {
    const int data = Wire.read();
    if (data >= 0) return (data >> pin) & 1;
  }
  __atomic_fetch_add(&_errors, 1U, __ATOMIC_RELAXED);
  return -1;
}

/**
 * Release the quasi-bidirectional pin before sampling. Polarity only affects interpretation.
 * |
 * O PCF8574 precisa de HIGH para funcionar como entrada em ambas as polaridades.
 * O parâmetro pullUp decide qual nível representa o botão pressionado.
 */
bool ES_PCF8574::_button(uint8_t pin, bool pullUp, ButtonEvent event) {
  if (pin >= 8) return false;
  const uint8_t bit = uint8_t(1U << pin);
  _lock();
  if (_attached(pin) || (_driven & bit)) { _unlock(); return false; }
  if (!(_value & bit) || _pwmDutyCycle[pin]) {
    if (!_configureLocked(bit, 100, 0)) {
      _unlock();
      return false;
    }
    _pwmDutyCycle[pin] = 0;
  }
  const int level = _readPin(pin);
  bool result = false;
  if (level >= 0) {
    const bool pressed = pullUp ? level == LOW : level == HIGH;
    if (event == ButtonEvent::Hold) {
      result = pressed;
    } else {
      // Separate edges, even when queried in the same loop.
      // Cada método conserva seu histórico, mesmo se ambos forem chamados no mesmo loop.
      const bool active = event == ButtonEvent::Press ? pressed : !pressed;
      uint8_t &history = event == ButtonEvent::Press ? _btPress : _btRelease;
      result = active && !(history & bit);
      if (active) history |= bit;
      else history &= ~bit;
    }
  }
  _unlock();
  return result;
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< btHold >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Checks if the specified GPIO on the I2C PCF8574 expander is being used as a button input and is currently held down, considering the pullUp configuration.
 * Returns 'true' while the button remains pressed, according to the pullUp logic.
 * |
 * Verifica se a GPIO especificada na expansão I2C PCF8574 está sendo utilizada como entrada de botão e está pressionada, considerando a configuração de pullUp.
 * Retorna 'true' enquanto o botão permanecer pressionado, de acordo com a lógica do pullUp.
 * @param pin Number of the GPIO on the PCF8574 expander to be read. | Número da GPIO na expansão PCF8574 que será lida.
 * @param pullUp If true, the button is considered pressed when the pin reads LOW; if false, when the pin reads HIGH. | Se true, o botão é considerado pressionado quando o pino está em LOW; se false, quando o pino está em HIGH.
 * @return 'true' if the button is being held down according to the pullUp logic, otherwise 'false'. | 'true' se o botão estiver sendo pressionado conforme a lógica do pullUp, caso contrário, 'false'.
 */
boolean ES_PCF8574::btHold(uint8_t pin, boolean pullUp){
  return _button(pin, pullUp, ButtonEvent::Hold);
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< btPress >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Returns 'true' at the exact moment when the button connected to the specified GPIO on the I2C PCF8574 expander is pressed, considering the pullUp configuration.
 * |
 * Retorna 'true' no exato momento em que o botão conectado à GPIO especificada na expansão I2C PCF8574 é pressionado, considerando a configuração de pullUp.
 * @param pin Number of the GPIO on the PCF8574 expansion to be read. | Número da GPIO na expansão PCF8574 que será lida.
 * @param pullUp If true, the button is considered pressed when the pin reads LOW; if false, when the pin reads HIGH. | Se true, o botão é considerado pressionado quando o pino está em LOW; se false, quando o pino está em HIGH.
 * @return 'true' if the button is pressed at the specified logical transition, otherwise 'false'. | 'true' se o botão for pressionado na transição lógica especificada, caso contrário, 'false'.
 */
boolean ES_PCF8574::btPress(uint8_t pin, boolean pullUp){
  return _button(pin, pullUp, ButtonEvent::Press);
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< btRelease >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Returns 'true' at the exact moment when the button connected to the specified GPIO on the I2C PCF8574 expander is released, considering the pullUp configuration.
 * |
 * Retorna 'true' no exato momento em que o botão conectado à GPIO especificada na expansão I2C PCF8574 é solto, considerando a configuração de pullUp.
 * @param pin Number of the GPIO on the PCF8574 expansion to be read. | Número da GPIO na expansão PCF8574 que será lida.
 * @param pullUp If true, the button is considered released when the pin reads HIGH; if false, when the pin reads LOW. | Se true, o botão é considerado solto quando o pino está em HIGH; se false, quando o pino está em LOW.
 * @return 'true' if the button is released at the specified logical transition, otherwise 'false'. | 'true' se o botão for solto na transição lógica especificada, caso contrário, 'false'.
 */
boolean ES_PCF8574::btRelease(uint8_t pin, boolean pullUp){
  return _button(pin, pullUp, ButtonEvent::Release);
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< pwmBegin >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Initializes the I2C expander with the PWM simulator enabled.
 * |
 * Inicializa o expansor I2C com o simulador PWM ativado.
*/
boolean ES_PCF8574::pwmBegin(){
  return begin(true, true);
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< pwmWrite >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Assigns values such as frequency and duty cycle to the simulated GPIO for the PWM signal. Attention: the maximum frequency cannot exceed 200 Hz.
 * | 
 * Atribui valores como frequência e ciclo de trabalho à GPIO simulada para o sinal PWM. Atenção: a frequência máxima não pode exceder 200 Hz.
 * @param pin Number of the GPIO to be used. | Número da GPIO a ser utilizada.
 * @param dutyCycle Duty cycle value as a percentage of the PWM signal. Acceptable values range from 0% to 100%. | Informação do tamanho do ciclo de trabalho em porcentagem do sinal PWM. Os valores aceitáveis estão entre 0% e 100%.
 * @param frequency 1 to 200 Hz. Zero forces LOW. | De 1 a 200 Hz. Zero força LOW.
*/
void ES_PCF8574::pwmWrite(uint8_t pin, uint8_t dutyCycle, uint16_t frequency){
  if (pin >= 8) return;
  pwmWriteMask(uint8_t(1U<<pin), dutyCycle, frequency);
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< pwmEffectiveFrequency >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Return the nominal frequency of pwmWriteMask. Static levels return zero.
 * |
 * Calcula a frequência da máscara. Mantém o duty solicitado e reserva pelo
 * menos 500 µs nominais em cada nível. Retorna zero para níveis constantes.
 * @param duty Percent from 0 to 100. | Percentual de 0 a 100.
 * @param frequency Requested frequency in Hz. | Frequência solicitada em Hz.
 */
uint16_t ES_PCF8574::pwmEffectiveFrequency(uint8_t duty, uint16_t frequency) {
  if (!duty || duty>=100 || !frequency) return 0;
  const uint16_t shortest = duty<=50 ? duty : 100-duty;
  const uint16_t limit = 10000U * shortest / ES_PCF8574_PWM_MIN_PHASE_US;
  if (frequency > ES_PCF8574_PWM_MAX_HZ) frequency = ES_PCF8574_PWM_MAX_HZ;
  return frequency < limit ? frequency : limit;
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< pwmWriteMask >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Configure a group. Stopped channels share one start time.
 * |
 * Configura vários pinos com a mesma referência de partida. Canais já ativos
 * preservam o ciclo em andamento. O bit zero da máscara corresponde a EX0.
 * @param mask Selected pins. | Pinos selecionados, por exemplo 0x03 para EX0 e EX1.
 * @param duty Duty cycle in percent. | Percentual de tempo em nível alto.
 * @param frequency Requested frequency in Hz. | Frequência solicitada em Hz.
 * @return Accepted command or confirmed static write. | Comando aceito ou nível fixo confirmado.
 */
bool ES_PCF8574::pwmWriteMask(uint8_t mask, uint8_t duty, uint16_t frequency) {
  if (!mask) return false;
  if (duty>100) duty=100;
  if (!frequency) duty=0;
  return _configurePwm(mask, duty, pwmEffectiveFrequency(duty,frequency));
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< Servos | Servomotores >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
// Profiles are starting points, not mechanical limits. Keep the shared table in flash.
// Perfis iniciais em flash. Confira a revisão e calibre o exemplar antes de usar extremos.
bool ES_PCF8574::servoBegin(uint8_t pin, ES_ServoProfile profile) {
  struct Preset { uint16_t angle, low, mid, high; }; // Zero denotes continuous. | Zero indica giro.
  static constexpr Preset table[] = {
    {  0,1000,1500,2000}, // Generic continuous | Contínuo genérico
    {180,1000,1500,2000}, // MG996R Robot 180, nominal
    {  0,1000,1500,2000}, // MG996R continuous
    {180,1000,1500,2000}, // SG90, logical scale | Escala lógica
    {180,1000,1500,2000}, // MG90S, logical scale | Escala lógica
    {120, 900,1500,2100}, // FS90
    {  0, 700,1500,2300}, // FS90R
    {120, 900,1500,2100}, // HS-55
    {180, 500,1500,2500}, // SER0049
    {180, 500,1500,2500}  // SER0047
  };
  const unsigned i = static_cast<unsigned>(profile);
  if (i >= sizeof(table)/sizeof(table[0])) return false;
  const Preset &p = table[i];
  return servoBegin(pin, p.angle, !p.angle, p.low, p.mid, p.high);
}

// Drop the whole old mapping on reassignment. | Remove os dois vínculos de um par reaproveitado.
void ES_PCF8574::_releaseOldPairs(uint8_t mask) {
  for (unsigned i=0; i<4; ++i)
    if (mask & (_motorPin1[i] | _motorPin2[i])) _motorPin1[i] = _motorPin2[i] = 0;
}

bool ES_PCF8574::_servoConflict(uint8_t mask) const {
  if (!_servos) return false;
  for (unsigned i=0; i<8; ++i)
    if ((mask & (1U<<i)) && _servos[i].range) return true;
  return false;
}

// Release only after a confirmed LOW. | Só libera o perfil depois de confirmar LOW.
void ES_PCF8574::_releaseServos(uint8_t mask) {
  if (!_servos) return;
  _setMoving(mask, false);
  bool used = false;
  for (unsigned i=0; i<8; ++i) {
    if (mask & (1U<<i)) _servos[i].range = 0;
    if (_servos[i].range) used = true;
  }
  if (!used) {
    free(_servos);
    _servos = nullptr;
  }
}

/**
 * Attach a positional or continuous servo. The first position is unknown.
 * Configura um servo sem presumir o ângulo inicial. No modo contínuo ignora
 * o curso e solicita o neutro imediatamente. Reconfigurar apaga a velocidade.
 */
bool ES_PCF8574::servoBegin(uint8_t pin, uint16_t maxAngle, bool continuous,
                           uint16_t minPulse, uint16_t centerPulse, uint16_t maxPulse) {
  if (pin >= 8 || (!continuous && (!maxAngle || maxAngle > 360)) ||
      minPulse < 500 || minPulse >= centerPulse || centerPulse >= maxPulse || maxPulse > 2500)
    return false;
  if (!_isI2CInitialized && !begin()) return false;
  if (!_startPwmTask()) return false;
  const uint8_t bit = uint8_t(1U << pin);
  _lock();
  if ((_motorPins & bit) || _requiresLow) { _unlock(); return false; }
  // No heap use for profiles until the first attachment. | Só aloca no primeiro servo.
  if (!_servos) _servos = static_cast<ServoState*>(calloc(8, sizeof(ServoState)));
  if (!_servos) { _unlock(); return false; }
  if (((_value & bit) || _pwmDutyCycle[pin]) && !_configureLocked(bit, 0, 0)) {
    _releaseServos(0);
    _unlock();
    return false;
  }
  _servos[pin] = ServoState{uint16_t(continuous ? UINT16_MAX : maxAngle),
                            minPulse, centerPulse, maxPulse, 0, 0, 0, 0};
  _setMoving(bit, false);
  const bool ok = !continuous || _pulse(pin, centerPulse);
  if (ok) _releaseOldPairs(bit);
  else _releaseServos(bit);
  _unlock();
  return ok;
}

// Piecewise interpolation preserves the calibrated center for asymmetric ranges.
// Interpolação inteira com dois trechos e arredondamento, inclusive para cursos ímpares.
uint16_t ES_PCF8574::_width(const ServoState &s) {
  const int32_t half = s.range == UINT16_MAX ? 100 : s.range * 25;
  const int32_t delta = s.range == UINT16_MAX ? s.current : s.current - half;
  if (delta < 0) return s.center - ((-delta)*(s.center-s.minimum) + half/2) / half;
  return s.center + (delta*(s.maximum-s.center) + half/2) / half;
}

// Distribute the first edges over the 20 ms frame without shifting existing channels.
// Distribui as partidas por oito fases, sem reiniciar os pulsos dos canais já ativos.
bool ES_PCF8574::_pulse(uint8_t pin, uint16_t us) {
  const bool start = us && !_pwmFrequency[pin] && _attached(pin);
  if (!_configureLocked(uint8_t(1U<<pin), us, us ? 50 : 0)) return false;
  if (start) {
    static constexpr uint8_t slot[] = {0,4,2,6,1,5,3,7};
    for (unsigned i=0; i<8; ++i) {
      if (i == pin || !_attached(i) || !_pwmFrequency[i]) continue;
      // A falling edge plus the pending low time gives the next rising edge.
      // A queda somada ao intervalo baixo aponta para a próxima subida.
      const uint32_t rise = _nextEdge[i] + _lowPending[i];
      const int32_t offset = int32_t(rise - _nextEdge[pin]) + (slot[pin]-slot[i])*2500;
      _nextEdge[pin] += (offset % 20000 + 20000) % 20000;
      break;
    }
  }
  return true;
}

// 300 degrees/s at the reference rate = 300 units/frame. No extra task or timer.
// Referência de 300 graus/s. A cada 20 ms avança 3 unidades por ponto percentual.
void ES_PCF8574::_advance(unsigned pin) {
  ServoState &s = _servos[pin];
  const int step = 3 * s.rate;
  const int diff = s.target - s.current;
  if (diff > step) s.current += step;
  else if (diff < -step) s.current -= step;
  else {
    s.current = s.target;
    s.rate = 0;
    _setMoving(uint8_t(1U<<pin), false);
  }
  _pwmDutyCycle[pin] = _width(s);
}

// A zero internal speed means "use the stored setting". | Zero interno indica usar o padrão.
bool ES_PCF8574::servoWrite(uint8_t pin, int16_t value) {
  return _writeServo(pin, value, 0);
}

bool ES_PCF8574::servoWrite(uint8_t pin, int16_t value, uint8_t speed) {
  return speed && speed <= 100 && _writeServo(pin, value, speed);
}

/**
 * The optional speed affects this command only. A new target starts at the
 * current interpolated position. | A velocidade opcional só vale para esta
 * ordem. Uma mudança de destino parte da posição calculada naquele instante.
 */
bool ES_PCF8574::_writeServo(uint8_t pin, int16_t value, uint8_t speed) {
  if (pin >= 8) return false;
  _lock();
  if (!_attached(pin) || _requiresLow) { _unlock(); return false; }
  ServoState &s = _servos[pin];
  if (!speed) speed = s.speed;
  if (s.range == UINT16_MAX) {
    if (value < -100 || value > 100) { _unlock(); return false; }
    // Preserve sign only when speed is set. Zero always requests neutral.
    // Com velocidade definida só o sinal importa. Zero sempre pede o neutro.
    s.current = (speed && value) ? (value > 0 ? speed : -int(speed)) : value;
  } else {
    if (value < 0 || value > s.range) { _unlock(); return false; }
    s.target = value * 50;
    if (speed && speed < 100 && _pwmDutyCycle[pin] && s.current != s.target) {
      s.rate = speed;
      _setMoving(uint8_t(1U<<pin), true);
      _unlock();
      return true;
    }
    s.current = s.target; // First command or full speed. | Primeira ordem ou velocidade máxima.
  }
  s.rate = 0;
  const bool ok = _pulse(pin, _width(s));
  _setMoving(uint8_t(1U<<pin), ok && s.range == UINT16_MAX && s.current);
  _unlock();
  return ok;
}

// Does not change a running movement. | Altera somente a velocidade das ordens futuras.
bool ES_PCF8574::servoSetSpeed(uint8_t pin, uint8_t speed) {
  if (pin >= 8 || !speed || speed > 100) return false;
  _lock();
  const bool ok = _attached(pin);
  if (ok) _servos[pin].speed = speed;
  _unlock();
  return ok;
}

// Direct pulse width overrides the ramp, keeping the persistent speed.
// Pulso direto interrompe a trajetória e conserva a velocidade permanente.
// Sem perfil, mantém a faixa original da 0.9.1 e a exigência de pwmBegin().
bool ES_PCF8574::servoWriteUs(uint8_t pin, uint16_t pulseUs) {
  if (pin >= 8) return false;
  _lock();
  ServoState *s = _attached(pin) ? &_servos[pin] : nullptr;
  const bool valid = !pulseUs || (pulseUs >= (s ? s->minimum : 1000) &&
                                  pulseUs <= (s ? s->maximum : 2000));
  const uint8_t bit = uint8_t(1U<<pin);
  const bool ok = valid && !(_motorPins & bit) && _pulse(pin, pulseUs);
  if (ok && pulseUs && !s) _releaseOldPairs(bit);
  if (ok && s) {
    s->rate = 0;
    _setMoving(bit, pulseUs && s->range == UINT16_MAX && pulseUs != s->center);
    if (pulseUs) {
      // Inverse calibration, rounded to the nearest internal unit.
      // Calibração inversa com arredondamento à unidade interna mais próxima.
      const int delta = int(pulseUs) - s->center;
      const int span = delta < 0 ? s->center-s->minimum : s->maximum-s->center;
      const int half = s->range == UINT16_MAX ? 100 : s->range*25;
      const int magnitude = ((delta < 0 ? -delta : delta)*half + span/2)/span;
      s->current = (s->range == UINT16_MAX ? 0 : half) + (delta < 0 ? -magnitude : magnitude);
    }
  }
  _unlock();
  return ok;
}

// Calculated command, never shaft feedback. | Comando calculado, sem leitura do eixo.
int16_t ES_PCF8574::servoRead(uint8_t pin) {
  if (pin >= 8) return INT16_MIN;
  _lock();
  int16_t result = INT16_MIN;
  if (_attached(pin) && _pwmDutyCycle[pin]) {
    const ServoState &s = _servos[pin];
    result = s.range == UINT16_MAX ? s.current : (s.current + 25)/50;
  }
  _unlock();
  return result;
}

// A PWM duty of 0..100 is not a servo pulse. | Percentual de PWM não é pulso de servo.
uint16_t ES_PCF8574::servoReadUs(uint8_t pin) {
  if (pin >= 8) return 0;
  _lock();
  const uint16_t us = _pwmDutyCycle[pin];
  _unlock();
  return us > 100 ? us : 0;
}

// Writers hold the mutex. Polling from loop() must never block a PWM edge.
// Escritas sob o mutex. A leitura frequente no loop não disputa o mutex do PWM.
void ES_PCF8574::_setMoving(uint8_t mask, bool moving) {
  const uint8_t bits = __atomic_load_n(&_moving, __ATOMIC_RELAXED);
  __atomic_store_n(&_moving, uint8_t(moving ? bits | mask : bits & ~mask), __ATOMIC_RELAXED);
}

// True during a ramp or a non-neutral continuous command.
// Indica rampa pendente ou comando contínuo diferente do neutro.
bool ES_PCF8574::servoIsMoving(uint8_t pin) {
  return pin < 8 && (__atomic_load_n(&_moving, __ATOMIC_RELAXED) & (1U<<pin));
}

// A profile can be attached before the first pulse. | O perfil pode aguardar o primeiro comando.
bool ES_PCF8574::servoAttached(uint8_t pin) {
  if (pin >= 8) return false;
  _lock();
  const bool result = _attached(pin);
  _unlock();
  return result;
}

// Detach does not cut power. | Interrompe os pulsos e libera o pino, sem cortar a alimentação.
bool ES_PCF8574::servoDetach(uint8_t pin) {
  if (pin >= 8) return false;
  _lock();
  const uint8_t mask = uint8_t(1U<<pin);
  const bool ok = _attached(pin) && _configureLocked(mask, 0, 0);
  if (ok) _releaseServos(mask);
  _unlock();
  return ok;
}

bool ES_PCF8574::_configurePwm(uint8_t mask, uint16_t duty, uint16_t hz) {
  _lock();
  // Refuse a conflicting mask as a whole. Always allow explicit LOW.
  // A máscara é indivisível. Mantém disponível a parada explícita em LOW.
  const bool ok = (!duty || (!(mask & _driven) && !_servoConflict(mask))) &&
                  _configureLocked(mask, duty, hz);
  if (ok && !duty) _releaseServos(mask);
  _unlock();
  return ok;
}

// Caller owns the mutex. | A operação já está protegida pelo mutex, inclusive na inversão do motor.
bool ES_PCF8574::_configureLocked(uint8_t mask, uint16_t duty, uint16_t hz) {
  if (hz && !_pwmTask) return false;
  if (!_isI2CInitialized || (duty && _requiresLow)) {
    return false;
  }
  const uint32_t now = uint32_t(esp_timer_get_time());
  bool wake = false;
  for (unsigned i=0; i<8; ++i) {
    if (!(mask & (1U<<i))) continue;
    if (hz != _pwmFrequency[i]) {
      // Frequency changes also take effect at the next cycle. Restarting
      // a live channel here could indefinitely postpone its falling edge.
      // Aguarda o próximo ciclo para mudar a frequência de um canal ativo.
      // Reiniciá-lo em cada ajuste poderia manter a saída em HIGH.
      if (!_pwmFrequency[i] || !hz) {
        wake = true;
        _nextEdge[i] = now;
        _lowPending[i] = 0;
        // At start only, align motor PWM to the servo grid. No delay on stop.
        // Na partida, agrupa subidas compatíveis em uma escrita (espera < 5 ms).
        // Não afeta paradas nem desloca um ciclo em curso.
        if (hz && duty <= 100 && !_servos && (_motorPins & (1U<<i)) && _driven) {
          // Nearby motor starts share an epoch. Otherwise an I2C transfer
          // separating the starts can delay every rise, but not every fall.
          // Agrupa partidas consecutivas sem encurtar a primeira fase alta
          // abaixo da margem nominal. Não altera um canal que já está girando.
          const uint32_t high = 10000U*duty/hz;
          for (unsigned j=0; j<8; ++j) {
            if (!(_driven & (1U<<j)) || !_pwmFrequency[j]) continue;
            uint32_t rise = _nextEdge[j];
            if (_lowPending[j]) rise += _lowPending[j] - 1000000U/_pwmFrequency[j];
            const int32_t diff = int32_t(rise-now);
            if (diff >= -500 && diff <= 500 &&
                int32_t(high)+diff >= ES_PCF8574_PWM_MIN_PHASE_US) {
              _nextEdge[i] = rise;
              break;
            }
          }
        } else if (hz && duty <= 100 && _servos && (_motorPins & (1U<<i))) {
          for (unsigned j=0; j<8; ++j) {
            if (!_attached(j) || !_pwmFrequency[j]) continue;
            int32_t diff = int32_t(_nextEdge[j] + _lowPending[j] - now);
            // When possible place short motor pulses in the unused half-slot.
            // Evita que uma queda próxima ao servo alongue o PWM curto do motor.
            const uint32_t fall = (10000U*duty/hz) % 5000U;
            if (200U % hz == 0 && fall && !_servoConflict(j < 4 ? 0xF0 : 0x0F)) {
              // Leave room before the next slot or share its edge exactly.
              // Deixa margem antes da próxima fase ou coincide com sua borda.
              if (fall < 2500U-servoGuardUs) diff += 2500;
              else if (fall < 2500U) diff += 5000U-fall;
              else if (fall >= 5000U-servoGuardUs) diff += 7500U-fall;
            }
            _nextEdge[i] += (diff % 5000 + 5000) % 5000;
            break;
          }
        }
      }
      _periodRem[i] = 0;
    } else if (duty == _pwmDutyCycle[i]) continue;
    _shortRem[i] = 0;
    _pwmFrequency[i] = hz;
    _pwmDutyCycle[i] = duty;
  }
  bool ok = true;
  if (!hz) {
    if (duty) _value |= mask;
    else {
      _value &= ~mask;
      // Only release a running pair when both inputs are explicitly cleared.
      // Só libera a proteção da ponte após uma parada do par completo.
      if (_driven & mask) {
        for (unsigned id=0; id<4; ++id) {
          const uint8_t pair = _motorPin1[id] | _motorPin2[id];
          if ((pair & mask) == pair) _driven &= ~pair;
        }
      }
    }
    ok = _flushPort();  // Always send a stop. | Uma parada explícita sempre grava o byte.
    if (!ok) _cancelFailedPwm();
    else {
      _retryLow = 0;
      _requiresLow = false;
    }
  }
  if ((wake || !ok) && _pwmTask) xTaskNotifyGive(_pwmTask);
  return ok;
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< motorBegin >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * This method is responsible for associating two GPIOs of the I2C expander with an H-bridge for motor control.
 * | 
 * Este método é responsável por associar duas GPIOs da expansão i2C à ponte H para o controle de motores.
 * @param motorID Motor identification for control and association. | Identificação para o controle e associação do motor.
 * @param controlPin1 Control pin 1 of the I2C expander, responsible for motor acceleration and direction. | Pino de controle 1 da expansão i2C, responsável pela aceleração e direção do motor.
 * @param controlPin2 Control pin 2 of the I2C expander, responsible for motor acceleration and direction. | Pino de controle 2 da expansão i2C, responsável pela aceleração e direção do motor.
*/
boolean ES_PCF8574::motorBegin(uint8_t motorID, uint8_t controlPin1, uint8_t controlPin2){
  // IDs 0..3, distinct pins EX0..EX7. | Verifica os limites antes de acessar os vetores.
  if (motorID >= 4 || controlPin1 >= 8 || controlPin2 >= 8 || controlPin1 == controlPin2) return false;
  const uint8_t first = uint8_t(1U << controlPin1);
  const uint8_t second = uint8_t(1U << controlPin2);
  if (!_isI2CInitialized && !begin()) return false;
  if (!_startPwmTask()) return false;
  _lock();
  if (_servoConflict(first | second)) { _unlock(); return false; }
  for (unsigned id = 0; id < 4; ++id) {
    if (id != motorID && ((_motorPin1[id] | _motorPin2[id]) & (first | second) & _motorPins)) {
      _unlock();
      return false;  // Never share a bridge input. | Não compartilha o pino entre dois motores.
    }
  }
  // Clear only the old and new pair. | Desliga só o par antigo e o novo, preservando os demais.
  const uint8_t pins = first | second | _motorPin1[motorID] | _motorPin2[motorID];
  const bool ok = _configureLocked(pins, 0, 0);
  if (ok) {
    _motorPins = (_motorPins & ~pins) | first | second;
    _releaseOldPairs(first | second);
    _motorPin1[motorID] = first;
    _motorPin2[motorID] = second;
  }
  _unlock();
  return ok;
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< motorStop >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Stops the motor indicated by the 'motorID' parameter.
 * |
 * Interrompe o motor indicado pelo parâmetro 'motorID'.
 * @param motorID Identification for motor control and association. | Identificação para o controle e associação do motor.
*/
void ES_PCF8574::motorStop(uint8_t motorID){
  _drive(motorID, false, 0);
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< motorRotationA >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Activates the motor with the specified ID to rotate in the 'A' direction at a specific speed.
 * |
 * Aciona o motor com base na sua ID para girar na direção 'A', com uma velocidade específica.
 * @param motorID Identification for motor control and association. | Identificação para o controle e associação do motor.
 * @param speed Speed at which the motor should rotate. This value should range from 0% to 100% of its maximum speed. | Velocidade na qual o motor deve girar. Esse valor deve variar entre 0% e 100% de sua velocidade máxima.
*/
void ES_PCF8574::motorRotationA(uint8_t motorID, uint8_t speed){
  _drive(motorID, false, speed);
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< motorRotationB >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Activates the motor with the specified ID to rotate in the 'B' direction at a specific speed.
 * |
 * Aciona o motor com base na sua ID para girar na direção 'B', com uma velocidade específica.
 * @param motorID Identification for motor control and association. | Identificação para o controle e associação do motor.
 * @param speed Speed at which the motor should rotate. This value should range from 0% to 100% of its maximum speed. | Velocidade na qual o motor deve girar. Esse valor deve variar entre 0% e 100% de sua velocidade máxima.
*/
void ES_PCF8574::motorRotationB(uint8_t motorID, uint8_t speed){
  _drive(motorID, true, speed);
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< invertMotorCommands >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Inverts the direction of the 'motorRotationA' and 'motorRotationB' methods. Ideal for when the motor wires are not connected in the order in which the program was written.
 * |
 * Inverte a direção dos métodos 'motorRotationA' e 'motorRotationB'. Ideal para quando os fios do motor não foram ligados na ordem na qual o programa foi escrito.
 * @param motorID Identification for motor control and association. | Identificação para o controle e associação do motor.
*/
void ES_PCF8574::invertMotorCommands(uint8_t motorID){
  if (motorID >= 4) return;
  _lock();
  _inverted ^= 1U << motorID;
  _unlock();
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< invertMotorStatus >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Returns a boolean value indicating whether the motor has been configured to invert its rotation commands.
 * | 
 * Retorna um valor booleano indicando se o motor foi configurado para inverter seus comandos de rotação.
 * @param motorID Identification for motor control and association. | Identificação para o controle e associação do motor.
*/
boolean ES_PCF8574::invertMotorStatus(uint8_t motorID){
  if (motorID >= 4) return false;
  _lock();
  const bool inverted = (_inverted & (1U << motorID)) != 0;
  _unlock();
  return inverted;
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< getMotorFrequency >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Returns the frequency value in hertz associated with a specific motor.
 * |
 * Retorna o valor da frequência em hertz associado a um motor específico.
 * @param motorID Identification for motor control and association. | Identificação para o controle e associação do motor.
*/
uint8_t ES_PCF8574::getMotorFrequency(uint8_t motorID){
  if (motorID >= 4) return 0;
  _lock();
  const uint8_t frequency = _motorFrequency[motorID];
  _unlock();
  return frequency;
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< setMotorFrequency >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Sends a new frequency value in hertz associated with a specific motor.
 * |
 * Envia um novo valor da frequência em hertz associado a um motor específico.
 * @param motorID Identification for motor control and association. | Identificação para o controle e associação do motor.
 * @param frequency Frequency in hertz associated with the motor. | Frequência em hertz associado ao motor.
*/
void ES_PCF8574::setMotorFrequency(uint8_t motorID, uint8_t frequency){
  if (motorID >= 4) return;
  _lock();
  _motorFrequency[motorID] = frequency;  // Preserve the requested value. | Guarda o valor solicitado.
  _unlock();
}
// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< _drive >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Select a direction under a single lock. Clear the old pair and require an ACK
 * before enabling the opposite direction. No driver-specific dead time is assumed.
 * |
 * Protege toda a manobra com um único mutex. Na inversão, confirma ambos os
 * pinos em LOW antes de habilitar o sentido contrário. O tempo de segurança
 * específico do acionador deve ser avaliado separadamente.
 */
void ES_PCF8574::_drive(uint8_t motorID, bool directionB, uint8_t speed) {
  if (motorID >= 4) return;
  _lock();
  const uint8_t first = _motorPin1[motorID];
  const uint8_t second = _motorPin2[motorID];
  const uint8_t pair = first | second;
  if (!pair) {
    _unlock();
    return;
  }
  const uint8_t requested = _motorFrequency[motorID];
  _motorPins |= pair;
  if (!speed || !requested) {
    _configureLocked(pair, 0, 0);  // One write for both pins. | Uma escrita para o par.
    _unlock();
    return;
  }
  // Preserve the historical mapping, A on the second pin and B on the first.
  // Mantém o padrão original, sentido A no segundo pino e B no primeiro.
  const bool inverted = (_inverted & (1U << motorID)) != 0;
  const uint8_t on = directionB != inverted ? first : second;
  const uint8_t off = pair ^ on;
  const uint8_t offPin = __builtin_ctz(unsigned(off));  // Nonzero one-bit mask. | Máscara de um bit.
  if ((_value & off) || _pwmFrequency[offPin]) {
    if (!_configureLocked(pair, 0, 0)) {
      _unlock();
      return;
    }
  }
  if (speed > 100) speed = 100;
  const uint8_t onPin = __builtin_ctz(unsigned(on));
  if (speed != 100 || _pwmDutyCycle[onPin] != 100 || !(_value & on)) {
    const uint16_t hz = pwmEffectiveFrequency(speed, requested > 200 ? 200 : requested);
    if (_configureLocked(on, speed, hz)) _driven |= pair;
  } else {
    _driven |= pair;
  }
  _unlock();
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< pwmErrorCount >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * I2C and timer failures since construction. | Falhas de I2C e do temporizador desde a criação do objeto.
 */
uint32_t ES_PCF8574::pwmErrorCount() const {
  return __atomic_load_n(&_errors, __ATOMIC_RELAXED);
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< pwmOverrunCount >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
/**
 * Channels serviced with two or more overdue edges.
 * |
 * Conta atendimentos de um canal com duas ou mais transições já vencidas.
 */
uint32_t ES_PCF8574::pwmOverrunCount() const {
  return __atomic_load_n(&_overruns, __ATOMIC_RELAXED);
}

// An unacknowledged PWM write invalidates the output state. Stop generating
// pulses and request LOW on the PWM pins. Other digital bits are preserved.
// A disconnected or stuck bus cannot guarantee a physical stop.
// Em falha, cancela os canais PWM, preserva os bits digitais e tenta LOW
// até três vezes. Sem comunicação não há garantia de parada física.
void ES_PCF8574::_cancelFailedPwm() {
  _setMoving(EX_ALL, false);
  _driven = 0;
  for (unsigned i=0; i<8; ++i) {
    if (_attached(i)) _servos[i].rate = 0;
    if (_pwmDutyCycle[i]) _value &= ~(1U<<i);
    _pwmDutyCycle[i] = 0;
    _pwmFrequency[i] = 0;
  }
  _retryLow = 3;
  _requiresLow = true;
}

// Called by the worker with the mutex held. Keep all deadlines relative
// to the previous ideal edge, not to completion of the I2C transmission.
// Usa o prazo ideal anterior para evitar que o custo do I2C se acumule.
// O temporizador é rearmado somente se restar algum canal ativo ou nova tentativa.
uint32_t ES_PCF8574::_servicePwm() {
  if (_retryLow) {
    --_retryLow;
    if (!_flushPort()) return _retryLow ? 2000U : UINT32_MAX;
    _retryLow = 0;
    _requiresLow = false;
    return UINT32_MAX;
  }
  const uint32_t now = uint32_t(esp_timer_get_time());
  uint32_t nearest = UINT32_MAX;
  uint32_t nearestServo = UINT32_MAX;
  const uint8_t previous = _value;
  for (unsigned pin=0; pin<8; ++pin) {
    const uint16_t f = _pwmFrequency[pin];
    if (!f) continue;
    uint32_t &deadline = _nextEdge[pin];
    const uint8_t mask = uint8_t(1U<<pin);
    // Skip a badly delayed pulse instead of sending a runt or joining frames.
    // Descarta um pulso muito atrasado. Se a queda atrasou, reserva ao menos
    // 500 us em LOW antes da próxima subida, sem mudar a fase dos outros canais.
    if (_pwmDutyCycle[pin] > 100 && int32_t(now - deadline) >= 0) {
      const uint32_t rise = deadline + _lowPending[pin];
      if (_lowPending[pin] ? int32_t(rise-now) < 500 : now-rise > servoGuardUs) {
        __atomic_fetch_add(&_overruns, 1U, __ATOMIC_RELAXED);
        _value &= ~mask;
        deadline = now + 20499U - ((now + 499U - rise) % 20000U);
        _lowPending[pin] = 0;
      }
    }
    // Unsigned wrap is intentional. Bound recovery after a stall and
    // coalesce missed transitions instead of emitting a burst of old edges.
    // Considera a virada do relógio e limita a recuperação sem repetir bordas antigas.
    for (unsigned steps=0; int32_t(now-deadline)>=0; ++steps) {
      if (steps==1) __atomic_fetch_add(&_overruns,1U,__ATOMIC_RELAXED);
      if (steps==4) {
        deadline=now;
        _lowPending[pin]=0;
      }
      if (_lowPending[pin]) {
        _value &= ~mask;
        deadline += _lowPending[pin];
        _lowPending[pin]=0;
      } else {
        const uint32_t units = 1000000U + _periodRem[pin];
        const uint32_t period = units/f;
        _periodRem[pin] = units%f;
        // Update a position only on the next rising edge. | Nunca encurta o pulso em andamento.
        if (_attached(pin) && _servos[pin].rate) _advance(pin);
        const uint16_t duty = _pwmDutyCycle[pin];
        uint32_t high = duty;
        if (duty<=100) {
          const uint32_t shortUnits = 10000U*(duty<=50 ? duty : 100U-duty) + _shortRem[pin];
          const uint32_t shortTime = shortUnits/f;
          _shortRem[pin] = shortUnits%f;
          high = duty<=50 ? shortTime : period-shortTime;
        } else if (now-deadline > 40) {
          // A late rise must not shorten the commanded width. Keep the frame
          // phase and allow for a typical 15 us wakeup at the falling edge.
          // Compensa a subida tardia só neste quadro. Reserva 15 us para acordar.
          high += (now-deadline) - 15;
        }
        _value |= mask;
        _lowPending[pin] = period-high;
        deadline += high;
      }
    }
    const uint32_t left = deadline-now;
    if (_pwmDutyCycle[pin] > 100 && left < nearestServo) nearestServo = left;
    if (left<nearest) nearest=left;
  }
  if (_value!=previous && !_flushPort()) {
    _cancelFailedPwm();
    return 2000U;
  }
  if (nearest==UINT32_MAX) return UINT32_MAX;
  // A separate I2C write just before a servo edge can stretch its pulse.
  // Junta a borda PWM à do servo iminente. Os prazos seguintes não acumulam o ajuste.
  if (nearestServo != UINT32_MAX && nearestServo-nearest <= servoGuardUs) nearest = nearestServo;
  const uint32_t elapsed = uint32_t(esp_timer_get_time())-now;
  return nearest>elapsed+30 ? nearest-elapsed : 30;
}
