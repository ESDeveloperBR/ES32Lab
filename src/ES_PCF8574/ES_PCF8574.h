#ifndef ES_PCF8574_H
#define ES_PCF8574_H

#include <Arduino.h>
#include <Wire.h>
#include <type_traits>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <esp_timer.h>
#include "ES_TimeInterval/ES_TimeInterval.h"

#define ES_PCF8574_VERSION "0.9.2 update 12/30/2026"  // mm/dd/yyyy
#define ES_PCF8574_PWM_MAX_HZ 200
#define ES_PCF8574_PWM_MIN_PHASE_US 500

#define ES_PCF8574_TASK_PWM_SIM_STACK_DEPTH 4096  // Sets the amount of memory available for local variables and function calls within the PWM simulator. | Define a quantidade de memória disponível para as variáveis locais e chamadas de função dentro do simulador PWM.
#define ES_PCF8574_TASK_PWM_SIM_PRIORITY 2         // Represents the task priority. Higher values indicate higher priority. | Representa a prioridade da tarefa. Valores maiores indicam maior prioridade.
#define ES_PCF8574_TASK_PWM_SIM_CORE_ID 0          // Specifies the processor core where the PWM simulator will run. | Especifica o núcleo do processador onde o simulador PWM será executado.

#define EX0 0
#define EX1 1
#define EX2 2
#define EX3 3
#define EX4 4
#define EX5 5
#define EX6 6
#define EX7 7
#define EX_ALL 0xFF  // Mask only. | Máscara para pwmWriteMask(), não é índice de pino.

// A scoped type keeps numeric angles distinct from model IDs, including on C++11.
// O tipo dos perfis distingue nomes de modelos dos ângulos informados em graus.
enum class ES_ServoProfile : uint8_t {
  Continuous, MG996R180, MG996RContinuous, SG90, MG90S, FS90, FS90R, HS55, SER0049, SER0047
};
/// Continuous | Giro contínuo — 1000 / 1500 / 2000 µs (min / center / max). | Valores iniciais de servoBegin().
constexpr ES_ServoProfile SERVO_CONTINUOUS = ES_ServoProfile::Continuous;
/// 180° — 1000 / 1500 / 2000 µs (min / center / max). | Valores iniciais de servoBegin().
constexpr ES_ServoProfile SERVO_TOWERPRO_MG996R_180 = ES_ServoProfile::MG996R180;
/// Continuous | Giro contínuo — 1000 / 1500 / 2000 µs (min / center / max). | Valores iniciais de servoBegin().
constexpr ES_ServoProfile SERVO_MG996R_CONTINUOUS = ES_ServoProfile::MG996RContinuous;
/// 180° — 1000 / 1500 / 2000 µs (min / center / max). | Valores iniciais de servoBegin().
constexpr ES_ServoProfile SERVO_TOWERPRO_SG90 = ES_ServoProfile::SG90;
/// 180° — 1000 / 1500 / 2000 µs (min / center / max). | Valores iniciais de servoBegin().
constexpr ES_ServoProfile SERVO_TOWERPRO_MG90S = ES_ServoProfile::MG90S;
/// 120° — 900 / 1500 / 2100 µs (min / center / max). | Valores iniciais de servoBegin().
constexpr ES_ServoProfile SERVO_FEETECH_FS90 = ES_ServoProfile::FS90;
/// Continuous | Giro contínuo — 700 / 1500 / 2300 µs (min / center / max). | Valores iniciais de servoBegin().
constexpr ES_ServoProfile SERVO_FEETECH_FS90R = ES_ServoProfile::FS90R;
/// 120° — 900 / 1500 / 2100 µs (min / center / max). | Valores iniciais de servoBegin().
constexpr ES_ServoProfile SERVO_HITEC_HS55 = ES_ServoProfile::HS55;
/// 180° — 500 / 1500 / 2500 µs (min / center / max). | Valores iniciais de servoBegin().
constexpr ES_ServoProfile SERVO_DFROBOT_SER0049 = ES_ServoProfile::SER0049;
/// 180° — 500 / 1500 / 2500 µs (min / center / max). | Valores iniciais de servoBegin().
constexpr ES_ServoProfile SERVO_DFROBOT_SER0047 = ES_ServoProfile::SER0047;

class ES_PCF8574 {

  private:
    uint8_t _address; // I2C address of the PCF8574 expander. | Endereço I2C do expansor PCF8574.
    uint8_t _value = 0; // Default value for the GPIOs of the I2C expander. | Valor padrão para os GPIOs do expansor i2C.
    // One bit per key, separate histories. | Um bit por botão, com históricos independentes.
    uint8_t _btPress = 0;
    uint8_t _btRelease = 0xFF;
    enum class ButtonEvent : uint8_t { Hold, Press, Release };
    bool _button(uint8_t pin, bool pullUp, ButtonEvent event);
    int _readPin(uint8_t pin);  // -1 on communication failure. | -1 se a comunicação falhar.
    TaskHandle_t _pwmTask = nullptr;
    SemaphoreHandle_t _pwmMutex = nullptr;  // Allocated only when starting PWM.
    // One mutex per instance, only after PWM starts. | Um mutex por instância, só com PWM.
    void _lock() { if (_pwmMutex) xSemaphoreTake(_pwmMutex, portMAX_DELAY); }
    void _unlock() { if (_pwmMutex) xSemaphoreGive(_pwmMutex); }
    bool _startPwmTask();
    esp_timer_handle_t _pwmTimer = nullptr;
    uint32_t _errors = 0;
    uint32_t _overruns = 0;
    void _cancelFailedPwm();
    uint32_t _servicePwm();
    bool _flushPort();
    bool _configurePwm(uint8_t mask, uint16_t duty, uint16_t hz);
    bool _configureLocked(uint8_t mask, uint16_t duty, uint16_t hz);

    // Absolute deadlines modulo 2^32 us. | Prazos em microssegundos com retorno a zero.
    // Residues are in units of 1/f us. | Restos em unidades de 1/f de microssegundo.
    uint32_t _nextEdge[8] = {};
    uint32_t _lowPending[8] = {};
    // The remainders are always below the effective frequency (<= 200).
    // O teto de 200 Hz permite guardar frequências e restos em um byte.
    static_assert(ES_PCF8574_PWM_MAX_HZ <= UINT8_MAX, "PWM frequency must fit in one byte");
    uint8_t _periodRem[8] = {};
    uint8_t _shortRem[8] = {};
    uint16_t _pwmDutyCycle[8] = {}; // Percent or servo pulse width. | Percentual ou pulso do servo em µs.
    uint8_t _pwmFrequency[8] = {};

    uint8_t _motorFrequency[4] = {20, 20, 20, 20};
    // Masks, zero if unassigned. | Máscaras de pinos, zero se não configurado.
    uint8_t _motorPin1[4] = {};
    uint8_t _motorPin2[4] = {};
    uint8_t _inverted = 0;  // One bit per motor. | Um bit por motor.
    void _drive(uint8_t motorID, bool directionB, uint8_t speed);

    bool  _isI2CInitialized = false;
    uint8_t _retryLow = 0;
    bool _requiresLow = false;
    uint8_t _motorPins = 0;    // Pairs claimed since begin. | Pares reservados desde begin().
    uint8_t _driven = 0;       // Pins protected while driving. | Proteção durante o acionamento.
    uint8_t _moving = 0;       // Atomic snapshot. | Consulta de movimento sem bloquear o I2C.
    void _setMoving(uint8_t mask, bool moving);

    // One optional block shared by up to eight channels. Units of 1/50 degree
    // preserve slow steps without floats. | Um bloco opcional para os oito
    // canais. A unidade de 1/50 de grau preserva movimentos lentos sem float.
    struct ServoState {
      uint16_t range, minimum, center, maximum; // 0 = free, UINT16_MAX = continuous.
      int16_t current, target;  // Angle x 50, or signed percent. | Ângulo x 50 ou giro com sinal.
      uint8_t speed, rate;      // Persistent setting and current ramp. | Ajuste fixo e rampa atual.
    };
    ServoState *_servos = nullptr;
    bool _attached(unsigned pin) const { return _servos && _servos[pin].range; }
    bool _servoConflict(uint8_t mask) const;
    void _releaseOldPairs(uint8_t mask);
    void _releaseServos(uint8_t mask);
    bool _writeServo(uint8_t pin, int16_t value, uint8_t speed);
    bool _pulse(uint8_t pin, uint16_t us);
    static uint16_t _width(const ServoState &s);
    void _advance(unsigned pin);

  public:
    /**
     * @brief Create a PCF8574 instance. | Cria uma instância do expansor.
     * @param address 7-bit I2C address. | Endereço I2C de 7 bits, de 0x08 a 0x77.
     * @note Keep one global or static instance per device. | Use uma instância global ou estática por expansor.
     */
    ES_PCF8574(uint8_t address=0x20);

    /**
     * @brief Scan the I2C bus. | Procura dispositivos no barramento I2C.
     * @return Hex addresses or an empty string. | Endereços hexadecimais separados por vírgula ou texto vazio.
     */
    String scanI2C();

    /**
     * @brief Initialize all pins and reset signals. | Inicializa as oito portas e desfaz os sinais e perfis anteriores.
     * @param gpioInitLow True starts all pins LOW. | true inicia todas as portas em LOW e false em HIGH.
     * @param pwmSimulation Enable software PWM. | Use true para habilitar o PWM.
     * @return True on success. | true se a inicialização foi concluída e false em caso de falha.
     */
    boolean begin(boolean gpioInitLow = true, boolean pwmSimulation = false);

    /**
     * @brief Initialize all pins and reset signals. | Inicializa as oito portas e desfaz os sinais e perfis anteriores.
     * @param address 7-bit I2C address. | Endereço I2C de 7 bits, de 0x08 a 0x77.
     * @param gpioInitLow True starts all pins LOW. | true inicia todas as portas em LOW e false em HIGH.
     * @param pwmSimulation Enable software PWM. | Use true para habilitar o PWM.
     * @return True on success. | true se a inicialização foi concluída e false em caso de falha.
     */
    boolean begin(uint8_t address, boolean gpioInitLow = true, boolean pwmSimulation = false);

    /**
     * @brief Set one output. | Define o nível de uma saída.
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @param value HIGH or LOW. | HIGH ou LOW.
     * @note Detach a servo before reusing its pin. | Libere o perfil com servoDetach() antes de reutilizar a porta.
     */
    void digitalWrite(uint8_t pin, boolean value);

    /**
     * @brief Read a pin. | Lê o nível da porta.
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @return True for HIGH. | true para HIGH. LOW e falha de leitura retornam false.
     */
    boolean digitalRead(uint8_t pin);

    /**
     * @brief Read button state. | Consulta o estado atual do botão.
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @param pullUp True for a contact to GND. | Use true para um contato ligado ao GND.
     * @return True while pressed. | true enquanto estiver pressionado.
     */
    boolean btHold(uint8_t pin,    boolean pullUp = false);

    /**
     * @brief Detect a press. | Detecta uma nova pressão.
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @param pullUp True for a contact to GND. | Use true para um contato ligado ao GND.
     * @return True once per press. | true uma vez a cada pressão detectada.
     */
    boolean btPress(uint8_t pin,   boolean pullUp = false);

    /**
     * @brief Detect a release. | Detecta a soltura do botão.
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @param pullUp True for a contact to GND. | Use true para um contato ligado ao GND.
     * @return True on release after a press. | true ao soltar após observar o botão pressionado.
     */
    boolean btRelease(uint8_t pin, boolean pullUp = false);

    /**
     * @brief Start PWM and set all outputs LOW. | Inicia o PWM com as oito saídas em LOW.
     * @return True on success. | true se a inicialização foi concluída e false em caso de falha.
     * @note Call before configuring outputs. | Equivale a begin(true, true). Chame antes de programar as saídas.
     */
    boolean pwmBegin();

    /**
     * @brief Set PWM on one pin. | Configura o PWM de uma porta.
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @param dutyCycle Duty cycle, 0 to 100%. | Tempo em HIGH como porcentagem do período, de 0 a 100%.
     * @param frequency Requested Hz, capped at 200. | Frequência pedida em Hz, limitada a 200. Zero solicita LOW.
     */
    void pwmWrite(uint8_t pin, uint8_t dutyCycle = 50, uint16_t frequency = 1);

    /**
     * @brief Set PWM on several pins. | Configura o mesmo PWM em várias portas.
     * @param mask Bit 0 selects EX0. | O bit 0 seleciona EX0. EX_ALL seleciona as oito portas.
     * @param dutyCycle Duty cycle, 0 to 100%. | Tempo em HIGH como porcentagem do período, de 0 a 100%.
     * @param frequency Requested Hz, capped at 200. | Frequência pedida em Hz, limitada a 200. Zero solicita LOW.
     * @return True if accepted. | true se o comando foi aceito e false se foi recusado.
     * @note A confirmed LOW releases selected profiles. | LOW confirmado libera os perfis de servo selecionados.
     */
    bool pwmWriteMask(uint8_t mask, uint8_t dutyCycle, uint16_t frequency);

    /**
     * @brief Calculate nominal PWM frequency. | Calcula a frequência nominal sem acionar as saídas.
     * @param dutyCycle Duty cycle, 0 to 100%. | Tempo em HIGH como porcentagem do período, de 0 a 100%.
     * @param frequency Requested Hz, capped at 200. | Frequência pedida em Hz, limitada a 200. Zero solicita LOW.
     * @return Hz or zero for a steady level. | Frequência em Hz ou zero para nível constante.
     */
    static uint16_t pwmEffectiveFrequency(uint8_t dutyCycle, uint16_t frequency);

    /**
     * @brief Configure a 50 Hz servo. | Configura um servo de posição ou de giro contínuo a 50 Hz.
     *
     * Use servoBegin(EX2, SERVO_TOWERPRO_MG996R_180).
     *
     * Profiles | Perfis disponíveis
     * - 180° — SERVO_TOWERPRO_MG996R_180, SERVO_TOWERPRO_SG90, SERVO_TOWERPRO_MG90S
     * - 180° — SERVO_DFROBOT_SER0049, SERVO_DFROBOT_SER0047
     * - 120° — SERVO_FEETECH_FS90, SERVO_HITEC_HS55
     * - Continuous | Giro contínuo — SERVO_CONTINUOUS, SERVO_MG996R_CONTINUOUS, SERVO_FEETECH_FS90R
     *
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @param maxAngle Positional range, 1 to 360°. | Curso de 1 a 360°. Ignorado no giro contínuo.
     * @param continuous True for continuous rotation. | Use true para giro contínuo. 360 sozinho indica posição.
     * @param minPulse Minimum pulse in µs. | Pulso mínimo em µs, a partir de 500.
     * @param centerPulse Center or neutral in µs. | Centro ou neutro em µs, entre os extremos.
     * @param maxPulse Maximum pulse in µs. | Pulso máximo em µs, até 2500.
     * @return True on success. | true se a inicialização foi concluída e false em caso de falha.
     */
    bool servoBegin(uint8_t pin, uint16_t maxAngle = 180, bool continuous = false,
                    uint16_t minPulse = 1000, uint16_t centerPulse = 1500, uint16_t maxPulse = 2000);

    /**
     * @brief Select a 50 Hz servo profile. | Seleciona um perfil de servo a 50 Hz.
     *
     * Use servoBegin(EX2, SERVO_TOWERPRO_MG996R_180).
     *
     * Profiles | Perfis disponíveis
     * - 180° — SERVO_TOWERPRO_MG996R_180, SERVO_TOWERPRO_SG90, SERVO_TOWERPRO_MG90S
     * - 180° — SERVO_DFROBOT_SER0049, SERVO_DFROBOT_SER0047
     * - 120° — SERVO_FEETECH_FS90, SERVO_HITEC_HS55
     * - Continuous | Giro contínuo — SERVO_CONTINUOUS, SERVO_MG996R_CONTINUOUS, SERVO_FEETECH_FS90R
     *
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @param profile Choose a preset from the list. | Escolha uma das constantes da lista.
     * @return True on success. | true se a inicialização foi concluída e false em caso de falha.
     * @note Check calibration. | Confira o tipo e a calibração do seu servo.
     */
    bool servoBegin(uint8_t pin, ES_ServoProfile profile);
    // A bool in the angle position would silently select one degree.
    // No segundo argumento use o perfil SERVO_CONTINUOUS, nunca true.
    template<typename T, typename std::enable_if<std::is_same<T, bool>::value, int>::type = 0>
    bool servoBegin(uint8_t, T) = delete;
    // Prevent a pulse width silently converting to true. | Evita confundir pulso com o modo.
    template<typename T> bool servoBegin(uint8_t, uint16_t, T, uint16_t = 1000,
                                         uint16_t = 1500, uint16_t = 2000) = delete;

    /**
     * @brief Set position or rotation. | Comanda a posição ou o giro conforme o perfil.
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @param value Position in degrees or signed rotation. | Posição em graus ou giro de -100 a +100. No giro, 0 pede neutro.
     * @return True if accepted. | true se o comando foi aceito e false se foi recusado.
     * @note Uses the saved speed if set. | Com velocidade guardada, apenas o sinal de um giro diferente de zero define o sentido.
     */
    bool servoWrite(uint8_t pin, int16_t value);

    /**
     * @brief Override speed for one command. | Altera a velocidade apenas neste comando.
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @param value Position in degrees or signed rotation. | Posição em graus ou giro de -100 a +100. No giro, 0 pede neutro.
     * @param speed Speed, 1 to 100%. | Velocidade de 1 a 100%.
     * @return True if accepted. | true se o comando foi aceito e false se foi recusado.
     * @note Saved speed stays unchanged. | O próximo comando sem velocidade volta a usar o ajuste de servoSetSpeed().
     */
    bool servoWrite(uint8_t pin, int16_t value, uint8_t speed);

    /**
     * @brief Set speed for later commands on this pin. | Guarda a velocidade desta porta para as próximas chamadas.
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @param speed Speed, 1 to 100%. | Velocidade de 1 a 100%.
     * @return True if accepted. | true se o comando foi aceito e false se foi recusado.
     * @note Does not affect a running motion. | Não altera o movimento em andamento.
     */
    bool servoSetSpeed(uint8_t pin, uint8_t speed);

    /**
     * @brief Set pulse width at 50 Hz. | Controla diretamente a largura do pulso a 50 Hz.
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @param pulseUs Pulse in µs. | Use a faixa calibrada ou 1000 a 2000 µs sem perfil. Zero suspende os pulsos e mantém o perfil.
     * @return True if accepted. | true se o comando foi aceito e false se foi recusado.
     */
    bool servoWriteUs(uint8_t pin, uint16_t pulseUs);

    /**
     * @brief Read the calculated command. | Consulta o comando calculado, sem medir o eixo.
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @return Degrees, signed rotation or INT16_MIN. | Graus ou giro com sinal. INT16_MIN indica ausência de comando com perfil.
     */
    int16_t servoRead(uint8_t pin);

    /**
     * @brief Read the programmed pulse. | Consulta a largura programada do pulso.
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @return Pulse in µs or zero if inactive. | Largura em µs ou zero sem pulso de servo.
     */
    uint16_t servoReadUs(uint8_t pin);

    /**
     * @brief Check motion command. | Consulta o movimento programado.
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @return True during a ramp or non-neutral rotation. | true durante a trajetória ou o comando de giro fora do neutro.
     * @note No shaft feedback. | Não mede o movimento físico do eixo.
     */
    bool servoIsMoving(uint8_t pin);

    /**
     * @brief Check for a profile. | Verifica se a porta tem um perfil.
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @return True if configured. | true se houver perfil, mesmo com os pulsos suspensos.
     */
    bool servoAttached(uint8_t pin);

    /**
     * @brief Stop pulses and release the servo profile. | Interrompe os pulsos e libera o perfil.
     * @param pin Expander pin EX0 to EX7. | Porta do expansor entre EX0 e EX7.
     * @return True when LOW is confirmed. | true se liberou o perfil. Sem perfil ou sem confirmação de LOW, retorna false.
     */
    bool servoDetach(uint8_t pin);

    /**
     * @brief Read the error count. | Consulta as falhas de comunicação e do temporizador.
     * @return Count since construction. | Total acumulado desde a criação da instância.
     */
    uint32_t pwmErrorCount() const;

    /**
     * @brief Read timing overruns. | Consulta atrasos com múltiplas transições vencidas e quadros de servo descartados.
     * @return Count since construction. | Total acumulado desde a criação da instância.
     */
    uint32_t pwmOverrunCount() const;

    /**
     * @brief Assign two H-bridge pins to a motor. | Associa duas entradas da ponte H a um motor.
     * @param motorID Motor ID, 0 to 3. | Identificador do motor de 0 a 3.
     * @param controlPin1 First pin. | Primeira porta, EX4 ou EX6 na ponte da placa.
     * @param controlPin2 Second pin. | Segunda porta, EX5 ou EX7 na ponte da placa.
     * @return True on success. | true se a inicialização foi concluída e false em caso de falha.
     */
    boolean motorBegin(uint8_t motorID, uint8_t controlPin1, uint8_t controlPin2);

    /**
     * @brief Drive in direction A. | Aciona o motor no sentido A.
     * @param motorID Motor ID, 0 to 3. | Identificador do motor de 0 a 3.
     * @param speed Duty cycle, 0 to 100%. | Ciclo de trabalho de 0 a 100%. Zero para o motor.
     */
    void motorRotationA(uint8_t motorID, uint8_t speed);

    /**
     * @brief Drive in direction B. | Aciona o motor no sentido B.
     * @param motorID Motor ID, 0 to 3. | Identificador do motor de 0 a 3.
     * @param speed Duty cycle, 0 to 100%. | Ciclo de trabalho de 0 a 100%. Zero para o motor.
     */
    void motorRotationB(uint8_t motorID, uint8_t speed);

    /**
     * @brief Stop the motor. | Solicita LOW nas duas entradas da ponte e mantém o par associado.
     * @param motorID Motor ID, 0 to 3. | Identificador do motor de 0 a 3.
     */
    void motorStop(uint8_t motorID);

    /**
     * @brief Swap directions A and B. | Inverte os sentidos A e B para os próximos comandos.
     * @param motorID Motor ID, 0 to 3. | Identificador do motor de 0 a 3.
     */
    void invertMotorCommands(uint8_t motorID);

    /**
     * @brief Read the direction mapping. | Consulta a inversão dos comandos.
     * @param motorID Motor ID, 0 to 3. | Identificador do motor de 0 a 3.
     * @return True if inverted. | true quando os comandos estão invertidos.
     */
    boolean invertMotorStatus(uint8_t motorID);
    
    /**
     * @brief Read the requested frequency. | Consulta a frequência configurada do motor.
     * @param motorID Motor ID, 0 to 3. | Identificador do motor de 0 a 3.
     * @return Requested Hz. | Frequência pedida em Hz. O padrão é 20 Hz.
     */
    uint8_t getMotorFrequency(uint8_t motorID);

    /**
     * @brief Set frequency for the next rotation command. | Define a frequência da próxima ordem de rotação.
     * @param motorID Motor ID, 0 to 3. | Identificador do motor de 0 a 3.
     * @param frequency Motor PWM in Hz. | Use 1 a 200 Hz. Zero para na próxima ordem de rotação.
     */
    void setMotorFrequency(uint8_t motorID, uint8_t frequency);

};

#endif
