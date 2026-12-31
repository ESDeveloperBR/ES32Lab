| [Índice de classes contidas na LIB ES32Lab](https://github.com/ESDeveloperBR/ES32Lab#classes-disponíveis) |
| :------: |


---


# Documentação da Classe ES_PCF8574

A classe `ES_PCF8574` da biblioteca ES32Lab permite controlar oito portas digitais pelo barramento I²C. Na placa, essas portas são identificadas pelas constantes `EX0` a `EX7`. Você pode usá-las para ler botões, acionar LEDs, controlar motores pela ponte H e enviar comandos a servomotores.

Cada expansor tem um endereço I²C. Crie um objeto para cada endereço e use esse mesmo objeto para controlar todas as portas do dispositivo. Em um robô, por exemplo, o servo de direção pode usar `EX2` enquanto os motores das rodas ocupam `EX4` a `EX7`.

### **Principais Recursos**

- **Entradas e saídas digitais** permitem ler ou alterar uma porta de cada vez.
- **Controle de botões** distingue o instante em que o botão é pressionado, o tempo em que permanece pressionado e o momento em que é solto.
- **Simulação de PWM** permite configurar o ciclo de trabalho e a frequência de uma saída ou de um grupo de saídas.
- **Controle de servomotores** oferece perfis por modelo, calibração manual e comandos de posição ou de giro contínuo.
- **Controle de motores DC** permite ajustar o sentido, a velocidade e a frequência de cada motor ligado a uma ponte H.


---


## Índice

1. [Construtor](#construtor)
2. [Configuração no `setup()`](#configuração-no-setup)
    - [`begin()`](#begin)
    - [`pwmBegin()`](#pwmbegin)
3. [Scanner I2C](#scanner-i2c)
    - [`scanI2C()`](#scani2c)
4. [Controle das GPIOs](#controle-das-gpios)
    - [`digitalWrite(uint8_t pin, boolean value)`](#digitalwriteuint8_t-pin-boolean-value)
    - [`digitalRead(uint8_t pin)`](#digitalreaduint8_t-pin)
5. [Controle de Botões](#controle-de-botões)
    - [`btHold(uint8_t pin, boolean pullUp)`](#btholduint8_t-pin-boolean-pullup)
    - [`btPress(uint8_t pin, boolean pullUp)`](#btpressuint8_t-pin-boolean-pullup)
    - [`btRelease(uint8_t pin, boolean pullUp)`](#btreleaseuint8_t-pin-boolean-pullup)
6. [Simulação de PWM](#simulação-de-pwm)
    - [`pwmWrite(uint8_t pin, uint8_t dutyCycle, uint16_t frequency)`](#pwmwriteuint8_t-pin-uint8_t-dutycycle-uint16_t-frequency)
    - [`pwmWriteMask(uint8_t mask, uint8_t dutyCycle, uint16_t frequency)`](#pwmwritemaskuint8_t-mask-uint8_t-dutycycle-uint16_t-frequency)
    - [`pwmEffectiveFrequency(uint8_t dutyCycle, uint16_t frequency)`](#pwmeffectivefrequencyuint8_t-dutycycle-uint16_t-frequency)
7. [Controle de Servomotores](#controle-de-servomotores)
    - [`servoBegin(uint8_t pin, ES_ServoProfile profile)`](#servobeginuint8_t-pin-es_servoprofile-profile)
    - [Perfis disponíveis](#perfis-disponíveis)
    - [`servoBegin(uint8_t pin, uint16_t maxAngle, bool continuous, uint16_t minPulse, uint16_t centerPulse, uint16_t maxPulse)`](#servobeginuint8_t-pin-uint16_t-maxangle-bool-continuous-uint16_t-minpulse-uint16_t-centerpulse-uint16_t-maxpulse)
    - [`servoWrite(uint8_t pin, int16_t value)`](#servowriteuint8_t-pin-int16_t-value)
    - [`servoWrite(uint8_t pin, int16_t value, uint8_t speed)`](#servowriteuint8_t-pin-int16_t-value-uint8_t-speed)
    - [`servoSetSpeed(uint8_t pin, uint8_t speed)`](#servosetspeeduint8_t-pin-uint8_t-speed)
    - [`servoWriteUs(uint8_t pin, uint16_t pulseUs)`](#servowriteusuint8_t-pin-uint16_t-pulseus)
    - [`servoRead(uint8_t pin)`](#servoreaduint8_t-pin)
    - [`servoReadUs(uint8_t pin)`](#servoreadusuint8_t-pin)
    - [`servoIsMoving(uint8_t pin)`](#servoismovinguint8_t-pin)
    - [`servoAttached(uint8_t pin)`](#servoattacheduint8_t-pin)
    - [`servoDetach(uint8_t pin)`](#servodetachuint8_t-pin)
8. [Controle de Motores](#controle-de-motores)
    - [`motorBegin(uint8_t motorID, uint8_t controlPin1, uint8_t controlPin2)`](#motorbeginuint8_t-motorid-uint8_t-controlpin1-uint8_t-controlpin2)
    - [`motorRotationA(uint8_t motorID, uint8_t speed)`](#motorrotationauint8_t-motorid-uint8_t-speed)
    - [`motorRotationB(uint8_t motorID, uint8_t speed)`](#motorrotationbuint8_t-motorid-uint8_t-speed)
    - [`motorStop(uint8_t motorID)`](#motorstopuint8_t-motorid)
    - [`invertMotorCommands(uint8_t motorID)`](#invertmotorcommandsuint8_t-motorid)
    - [`invertMotorStatus(uint8_t motorID)`](#invertmotorstatusuint8_t-motorid)
    - [`setMotorFrequency(uint8_t motorID, uint8_t frequency)`](#setmotorfrequencyuint8_t-motorid-uint8_t-frequency)
    - [`getMotorFrequency(uint8_t motorID)`](#getmotorfrequencyuint8_t-motorid)
9. [Consulta de Contadores](#consulta-de-contadores)
    - [`pwmErrorCount()`](#pwmerrorcount)
    - [`pwmOverrunCount()`](#pwmoverruncount)
10. [Exemplo de Uso com Servomotor Posicional](#exemplo-de-uso-com-servomotor-posicional)
11. [Exemplos Oficiais](#exemplos-oficiais)


---


## Construtor

### `ES_PCF8574(uint8_t address = 0x20)`

Cria uma instância da classe e guarda o endereço do expansor. Declare o objeto fora de `setup()` e `loop()` para que todas as funções do programa possam utilizá-lo.

- **Parâmetro**
  - `address` representa o endereço I²C de 7 bits. O valor padrão é `0x20`, correspondente a A2, A1 e A0 em GND no PCF8574.

```cpp
#include <Arduino.h>
#include <ES32Lab.h>

ES_PCF8574 expander(0x20);  // Expansor da ES32Lab
```

Se o endereço for `0x20`, você também pode escrever `ES_PCF8574 expander;`. Nos exemplos seguintes, `expander` é o nome do objeto que representa o expansor.


---


## Configuração no `setup()`

Escolha a inicialização conforme os recursos do projeto. Para saídas digitais e botões, utilize `begin()`. Para gerar PWM percentual, utilize `pwmBegin()`. Os métodos `servoBegin()` e `motorBegin()` já iniciam os recursos necessários ao configurar o primeiro canal.

### `begin()`

Inicializa a comunicação I²C e define o nível inicial das oito portas do expansor.

#### Sintaxe

```cpp
boolean begin(boolean gpioInitLow = true, boolean pwmSimulation = false);
boolean begin(uint8_t address, boolean gpioInitLow = true, boolean pwmSimulation = false);
```

#### Parâmetros

| Parâmetro | Descrição | Valor padrão |
| --- | --- | --- |
| `address` | Seleciona um endereço I²C de `0x08` a `0x77`. | Endereço do objeto |
| `gpioInitLow` | Com `true`, todas as saídas começam em LOW. Com `false`, começam em HIGH. | `true` |
| `pwmSimulation` | Com `true`, habilita a geração de PWM por software. | `false` |

#### Retorno

O método retorna `true` quando conclui a inicialização e `false` quando não consegue inicializar o expansor ou o PWM solicitado.

#### Exemplo de Uso 1

Inicializa as portas em LOW para uso digital.

```cpp
if (!expander.begin()) return;
expander.digitalWrite(EX0, HIGH);
```

#### Exemplo de Uso 2

Inicia as saídas em LOW e habilita o PWM. O segundo argumento ativa a simulação.

```cpp
if (!expander.begin(true, true)) return;
expander.pwmWrite(EX1, 50, 4);
```

#### Exemplo de Uso 3

Seleciona outro endereço. Declarar o endereço como `uint8_t` distingue essa chamada da forma que recebe opções booleanas.

```cpp
const uint8_t endereco = 0x21;
if (!expander.begin(endereco, true, false)) return;
```

### `pwmBegin()`

Prepara o expansor para gerar PWM. Equivale a `begin(true, true)`.

- **Retorno** — `true` quando a inicialização é concluída ou `false` em caso de falha.
- **Exemplo de uso** — `if (!expander.pwmBegin()) return;`

**Dica de uso** — Chame `begin()` ou `pwmBegin()` antes de configurar os canais. Uma nova inicialização redefine as oito saídas e remove os perfis de servo. Para configurar outro servo, chame apenas `servoBegin()` na nova porta.


---


## Métodos da Classe

Os métodos estão organizados por função. Nos exemplos curtos, utilize as chamadas de configuração dentro de `setup()` e as consultas periódicas dentro de `loop()`.

### Scanner I2C

#### `scanI2C()`

Procura dispositivos que respondem no barramento I²C. Utilize a consulta antes de iniciar os sinais quando precisar identificar o endereço de um expansor.

- **Retorno** — Uma `String` com os endereços em hexadecimal separados por vírgula, como `"0x20, 0x21"`. A lista pode estar vazia se nenhum dispositivo responder ou se o barramento não estiver disponível.

```cpp
Serial.begin(115200);
Serial.println(expander.scanI2C());
```


---


### Controle das GPIOs

Cada porta pode ser utilizada como entrada ou saída. Para ler um contato externo, primeiro escreva HIGH na porta. Assim o contato poderá levá-la a LOW.

#### `digitalWrite(uint8_t pin, boolean value)`

Define o nível de uma saída. A escrita substitui o PWM percentual daquela porta. Se a porta tiver um perfil de servo, libere-o primeiro com `servoDetach()`.

- **Parâmetros**
  - `pin` seleciona uma porta de `EX0` a `EX7`.
  - `value` define o nível desejado, `HIGH` ou `LOW`.
- **Retorno** — O método é `void`.
- **Exemplo de uso** — `expander.digitalWrite(EX0, HIGH);`

#### `digitalRead(uint8_t pin)`

Lê o nível elétrico presente na porta selecionada.

- **Parâmetro** — `pin` seleciona uma porta de `EX0` a `EX7`.
- **Retorno** — `true` indica HIGH. O valor `false` corresponde a LOW ou a uma leitura sem resposta. Para distinguir essas situações, consulte `pwmErrorCount()` antes e depois da leitura.

```cpp
expander.digitalWrite(EX2, HIGH);  // Libera a porta para a leitura.
bool nivel = expander.digitalRead(EX2);
```


---


### Controle de Botões

Os três métodos preparam a porta para leitura. Para um botão ligado entre a porta e GND, utilize `pullUp = true`. Quando você omite `pullUp`, o padrão é `false` e o botão é considerado pressionado quando a entrada está em HIGH.

#### `btHold(uint8_t pin, boolean pullUp)`

Consulta o estado atual do botão. É útil para manter uma ação enquanto o botão estiver pressionado.

- **Parâmetros** — `pin` indica a porta e `pullUp` seleciona a lógica de acionamento.
- **Retorno** — `true` enquanto o botão estiver pressionado.
- **Exemplo de uso** — `expander.digitalWrite(EX0, expander.btHold(EX2, true));`

#### `btPress(uint8_t pin, boolean pullUp)`

Identifica o momento em que o botão é pressionado. Se o botão já estiver pressionado na primeira consulta, essa leitura também registra uma pressão.

- **Parâmetros** — `pin` indica a porta e `pullUp` seleciona a lógica de acionamento.
- **Retorno** — `true` uma vez a cada nova pressão detectada.
- **Exemplo de uso** — `if (expander.btPress(EX2, true)) Serial.println("Pressionou");`

#### `btRelease(uint8_t pin, boolean pullUp)`

Identifica a soltura depois de observar o botão pressionado.

- **Parâmetros** — `pin` indica a porta e `pullUp` seleciona a lógica de acionamento.
- **Retorno** — `true` uma vez a cada soltura detectada.
- **Exemplo de uso** — `if (expander.btRelease(EX2, true)) Serial.println("Soltou");`

**Dica de uso** — `btPress()` e `btRelease()` guardam estados independentes. Consulte ambos a cada passagem pelo `loop()` se precisar acompanhar as duas transições. Esses métodos não aplicam filtro de repique.


---


### Simulação de PWM

O ciclo de trabalho, também chamado de *duty cycle*, representa a porcentagem do período em que a saída fica em HIGH. Em um sinal de 20 Hz, cada período dura 50 ms. Com duty de 25%, a saída permanece 12,5 ms em HIGH e 37,5 ms em LOW.

#### `pwmWrite(uint8_t pin, uint8_t dutyCycle, uint16_t frequency)`

Configura uma saída individual após a inicialização do PWM.

- **Parâmetros**
  - `pin` seleciona uma porta de `EX0` a `EX7`.
  - `dutyCycle` define o ciclo de trabalho de 0 a 100%. O padrão é 50%.
  - `frequency` define a frequência em hertz. O padrão é 1 Hz e o limite é 200 Hz.
- **Retorno** — O método é `void`.

```cpp
expander.pwmWrite(EX0, 50, 2);   // Dois ciclos por segundo.
expander.pwmWrite(EX1, 25, 20);  // Vinte ciclos por segundo, com 25% em HIGH.
```

Duty ou frequência igual a zero solicita LOW. Duty de 100% com frequência positiva mantém a saída em HIGH.

#### `pwmWriteMask(uint8_t mask, uint8_t dutyCycle, uint16_t frequency)`

Aplica um único comando a várias portas. Use esse método, por exemplo, para iniciar dois LEDs com o mesmo ciclo de trabalho e manter as demais portas como estão.

- **Parâmetros**
  - `mask` seleciona as portas. Cada bit em 1 inclui uma porta, começando por `EX0` à direita.
  - `dutyCycle` define o ciclo de trabalho do grupo, de 0 a 100%.
  - `frequency` define a frequência em hertz, até 200 Hz.
- **Retorno** — `true` quando o comando é aceito. Uma máscara vazia ou um conflito de uso retorna `false`. Para um nível fixo, o retorno inclui a confirmação da escrita.

| Portas desejadas | Máscara | Forma equivalente |
| --- | --- | --- |
| EX0 e EX1 | `0b00000011` | `0x03` |
| EX0 e EX2 | `0b00000101` | `0x05` |
| EX0 a EX3 | `0b00001111` | `0x0F` |
| EX0 a EX7 | `0b11111111` | `EX_ALL` |

```cpp
// A operação << transforma o número da porta em um bit.
// A operação | reúne as portas no mesmo grupo.
const uint8_t grupo = (1U << EX0) | (1U << EX2);
if (!expander.pwmWriteMask(grupo, 50, 20)) return;
```

Para uma única saída, prefira `pwmWrite(EX0, 50, 20)`. O valor de `EX0` é zero e, como máscara, selecionaria um grupo vazio. Quando todas as portas estiverem livres e destinadas ao mesmo sinal, utilize `expander.pwmWriteMask(EX_ALL, 50, 20);`.

Um comando ativo é recusado para o grupo inteiro se incluir um perfil de servo ou uma das entradas de um motor acionado. Uma máscara que solicite LOW libera os perfis selecionados após confirmação da escrita. Para parar somente um motor, utilize `motorStop()`.

#### `pwmEffectiveFrequency(uint8_t dutyCycle, uint16_t frequency)`

Calcula a frequência nominal para um ciclo de trabalho antes de acionar as saídas. É um método estático e pode ser chamado diretamente pelo nome da classe.

- **Parâmetros** — `dutyCycle` é a porcentagem de tempo em HIGH e `frequency` é a frequência desejada em hertz.
- **Retorno** — Um `uint16_t` com a frequência nominal em hertz. Níveis constantes retornam zero.

A classe mantém o duty solicitado e reduz a frequência quando necessário para reservar pelo menos 500 µs nominais em cada nível. Por exemplo, 5% de um período a 200 Hz durariam 250 µs. A 100 Hz, os mesmos 5% duram 500 µs.

| Duty | Frequência solicitada | Retorno |
| ---: | ---: | ---: |
| 1% | 200 Hz | 20 Hz |
| 5% | 200 Hz | 100 Hz |
| 50% | 300 Hz | 200 Hz |
| 75% | 20 Hz | 20 Hz |
| 100% | 20 Hz | 0 Hz |

```cpp
uint16_t frequencia = ES_PCF8574::pwmEffectiveFrequency(5, 200);
Serial.println(frequencia);  // Exibe 100.
```

O resultado é um cálculo da programação. Para conferir a frequência física, meça a saída.


---

### Controle de Servomotores

A classe utiliza pulsos de 50 Hz, com período de 20 ms. O perfil de cada porta determina como interpretar o valor enviado a `servoWrite()`. Um servo posicional recebe um ângulo. Um servo de giro contínuo recebe o sentido e a intensidade do giro.

A saída do expansor fornece o sinal de controle. Ligue a alimentação do servo a uma fonte adequada ao modelo e mantenha o GND em comum com a ES32Lab. Reserve uma porta livre para cada sinal.

#### `servoBegin(uint8_t pin, ES_ServoProfile profile)`

Inicializa um servomotor com um perfil predefinido. Informe a porta e a constante correspondente ao tipo de servo. A constante é escrita sem aspas.

```cpp
// Servo posicional de 180 graus.
if (!expander.servoBegin(EX2, SERVO_TOWERPRO_MG996R_180)) return;

// Servo de giro contínuo.
if (!expander.servoBegin(EX3, SERVO_MG996R_CONTINUOUS)) return;
```

- **Parâmetros**
  - `pin` seleciona uma porta livre de `EX0` a `EX7`.
  - `profile` seleciona uma das constantes da tabela de perfis.
- **Retorno** — `true` quando a porta foi configurada ou `false` se o perfil, a porta ou a inicialização forem inválidos.

##### Perfis disponíveis

| Constante para `servoBegin()` | Modelo | Modo ou curso | Mínimo | Centro ou neutro | Máximo |
| --- | --- | --- | ---: | ---: | ---: |
| `SERVO_CONTINUOUS` | Genérico | Giro contínuo | 1000 µs | 1500 µs | 2000 µs |
| `SERVO_TOWERPRO_MG996R_180` | TowerPro MG996R Robot 180° | Posicional de 180° | 1000 µs | 1500 µs | 2000 µs |
| `SERVO_MG996R_CONTINUOUS` | MG996R de giro contínuo | Giro contínuo | 1000 µs | 1500 µs | 2000 µs |
| `SERVO_TOWERPRO_SG90` | TowerPro SG90 | Posicional de 180° | 1000 µs | 1500 µs | 2000 µs |
| `SERVO_TOWERPRO_MG90S` | TowerPro MG90S | Posicional de 180° | 1000 µs | 1500 µs | 2000 µs |
| `SERVO_FEETECH_FS90` | FEETECH FS90 | Posicional de 120° | 900 µs | 1500 µs | 2100 µs |
| `SERVO_FEETECH_FS90R` | FEETECH FS90R | Giro contínuo | 700 µs | 1500 µs | 2300 µs |
| `SERVO_HITEC_HS55` | Hitec HS-55 | Posicional de 120° | 900 µs | 1500 µs | 2100 µs |
| `SERVO_DFROBOT_SER0049` | DFRobot SER0049 | Posicional de 180° | 500 µs | 1500 µs | 2500 µs |
| `SERVO_DFROBOT_SER0047` | DFRobot SER0047 | Posicional de 180° | 500 µs | 1500 µs | 2500 µs |

Os valores da tabela são os ajustes iniciais da biblioteca. Confira o curso e os pulsos admitidos pelo seu servo. O nome MG996R e a indicação “360°” sozinhos não identificam o modo de controle. Escolha o perfil contínuo apenas quando o servo aceitar comandos de giro e parada.

#### `servoBegin(uint8_t pin, uint16_t maxAngle, bool continuous, uint16_t minPulse, uint16_t centerPulse, uint16_t maxPulse)`

Permite usar um servo genérico ou calibrar cada porta individualmente. Preencha os argumentos da esquerda para a direita. Os que forem omitidos no fim da chamada recebem os valores padrão.

##### Sintaxe

```cpp
bool servoBegin(uint8_t pin, uint16_t maxAngle = 180, bool continuous = false,
                uint16_t minPulse = 1000, uint16_t centerPulse = 1500,
                uint16_t maxPulse = 2000);
```

##### Parâmetros

| Parâmetro | Descrição | Padrão |
| --- | --- | --- |
| `pin` | Porta livre do expansor, de `EX0` a `EX7`. | Obrigatório |
| `maxAngle` | Curso do servo posicional, de 1° a 360°. No giro contínuo, a classe ignora esse valor. | `180` |
| `continuous` | `false` para posição ou `true` para giro contínuo. | `false` |
| `minPulse` | Largura do pulso em 0° ou giro de −100%. | `1000` µs |
| `centerPulse` | Largura do pulso no meio do curso ou no neutro. | `1500` µs |
| `maxPulse` | Largura do pulso no ângulo máximo ou giro de +100%. | `2000` µs |

A calibração deve respeitar `500 ≤ minPulse < centerPulse < maxPulse ≤ 2500`, em microssegundos. Ao informar os pulsos, inclua `true` ou `false` na terceira posição. O centro calibrado divide o curso em duas partes, que podem ter amplitudes de pulso diferentes.

##### Retorno

Retorna `true` quando a configuração é aceita. Retorna `false` para uma porta reservada à ponte H, um curso posicional inválido, uma calibração fora dos limites ou uma falha de inicialização.

##### Exemplo de Uso 1

Configuração pelo curso angular. Cada chamada configura um servo diferente.

```cpp
if (!expander.servoBegin(EX0)) return;             // Posicional de 180°.
if (!expander.servoBegin(EX1, 90)) return;         // Posicional de 90°.
if (!expander.servoBegin(EX2, 360)) return;        // Posicional de 360°.
if (!expander.servoBegin(EX3, 360, true)) return;  // Giro contínuo.
```

##### Exemplo de Uso 2

Calibração de um servo de 90° cujo centro corresponde a 1510 µs.

```cpp
if (!expander.servoBegin(
    EX2,    // Porta do expansor
    90,     // Curso máximo em graus
    false,  // Servo posicional
    1000,   // Pulso para 0°
    1510,   // Pulso para 45°
    2000    // Pulso para 90°
)) return;
```

Ao iniciar, um servo posicional aguarda em LOW a primeira ordem de posição. Um servo contínuo começa recebendo o pulso de neutro. Uma nova chamada a `servoBegin()` na mesma porta reinicia a configuração, inclusive a velocidade guardada.

#### `servoWrite(uint8_t pin, int16_t value)`

Comanda o servo usando o modo escolhido em `servoBegin()` e a velocidade configurada para a porta.

- **Parâmetros**
  - `pin` identifica a porta do servo.
  - `value` indica o ângulo de 0° até o curso configurado ou o giro de −100 a +100. No giro contínuo, o sinal define o sentido e zero solicita o neutro.
- **Retorno** — `true` se o comando for aceito. Uma porta sem perfil ou um valor fora da faixa retorna `false`.

| Chamada | Perfil posicional de 180° | Perfil de giro contínuo sem velocidade guardada |
| --- | --- | --- |
| `servoWrite(EX2, 45)` | Move para 45°. | Gira a +45%. |
| `servoWrite(EX2, 0)` | Move para 0°. | Solicita o neutro. |
| `servoWrite(EX2, -75)` | Recusa o comando. | Gira a −75%. |

No modo posicional, a primeira ordem estabelece a posição de referência diretamente. As próximas podem percorrer uma trajetória gradual. No giro contínuo, o sentido físico depende do servo e da montagem.

#### `servoWrite(uint8_t pin, int16_t value, uint8_t speed)`

Permite escolher a velocidade de um único comando sem modificar o ajuste de `servoSetSpeed()`.

- **Parâmetros**
  - `pin` identifica a porta do servo.
  - `value` indica o ângulo desejado ou o sentido do giro. No modo contínuo, qualquer valor positivo de 1 a 100 seleciona um sentido e qualquer valor negativo de −1 a −100 seleciona o outro.
  - `speed` define a velocidade de 1 a 100%. Zero é inválido como velocidade. Para parar o giro, use `servoWrite(pin, 0)`.
- **Retorno** — `true` quando o comando é aceito ou `false` quando a configuração ou os valores são inválidos.

```cpp
// Comandos independentes para um servo posicional já referenciado em EX2.
expander.servoWrite(EX2, 180, 25);  // Vai a 180° com velocidade de 25%.
expander.servoWrite(EX2, 90, 50);   // Vai a 90° com velocidade de 50%.
expander.servoWrite(EX2, 0, 100);   // Envia diretamente a posição de 0°.
```

Envie cada ordem no momento desejado. Uma nova posição durante o deslocamento substitui o destino anterior. Para completar um percurso antes de iniciar o próximo, consulte `servoIsMoving()`.

No posicional, velocidades de 1 a 99% geram etapas a cada 20 ms, com referência de 300° por segundo. A 25%, o comando de posição avança 75° por segundo. Um ajuste de 100% envia o destino diretamente. No contínuo, a porcentagem controla a intensidade do comando de giro. A velocidade mecânica depende do servo e da carga.

#### `servoSetSpeed(uint8_t pin, uint8_t speed)`

Guarda a velocidade na RAM para os próximos comandos da porta. Para mudar o ajuste, chame o método novamente. Reiniciar o ESP32, remover o perfil ou reconfigurar o servo apaga esse valor. O movimento em andamento mantém a velocidade com que foi iniciado.

- **Parâmetros** — `pin` seleciona o servo e `speed` recebe uma velocidade de 1 a 100%.
- **Retorno** — `true` se o ajuste for salvo ou `false` se o perfil ou a velocidade forem inválidos.

| Ordem de prioridade | Posicional | Giro contínuo |
| --- | --- | --- |
| 1. Velocidade informada em `servoWrite()` | Vale somente para o movimento atual. | O sinal de `value` define o sentido e `speed` define a intensidade. |
| 2. Velocidade guardada por `servoSetSpeed()` | Vale para as ordens sem velocidade explícita. | O sinal de `value` define o sentido e a velocidade guardada define a intensidade. |
| 3. Nenhuma velocidade definida | O destino é enviado diretamente. | O próprio `value` define o sentido e a intensidade. |

```cpp
// Com EX3 configurado para giro contínuo, execute as ordens em momentos distintos.
expander.servoSetSpeed(EX3, 40);   // Guarda 40% para esta porta.
expander.servoWrite(EX3, 1);       // Gira a +40%.
expander.servoWrite(EX3, -1, 80);  // Gira a -80% somente nesta ordem.
expander.servoWrite(EX3, -1);      // Volta a usar 40%, no sentido negativo.
expander.servoWrite(EX3, 0);       // Solicita o neutro e conserva o ajuste de 40%.
```

#### `servoWriteUs(uint8_t pin, uint16_t pulseUs)`

Define diretamente a largura do pulso em microssegundos. É útil para reproduzir o neutro de um servo contínuo ou uma posição cuja largura já seja conhecida.

- **Parâmetros**
  - `pin` indica a porta do servo.
  - `pulseUs` deve ficar entre o mínimo e o máximo calibrados. Sem perfil, inicialize o PWM com `pwmBegin()` e utilize de 1000 a 2000 µs. Zero suspende os pulsos.
- **Retorno** — `true` se o comando foi aceito ou `false` para uma porta indisponível, largura inválida ou comando recusado.

```cpp
// O neutro deste servo foi calibrado em 1510 µs.
if (!expander.servoBegin(EX3, 360, true, 1000, 1510, 2000)) return;
if (!expander.servoWriteUs(EX3, 1510)) return;
```

Um pulso direto interrompe a trajetória em andamento e conserva a velocidade guardada. Após suspender os pulsos com zero µs, a próxima posição volta a estabelecer uma referência direta.

#### `servoRead(uint8_t pin)`

Consulta o valor atual do comando. Durante uma trajetória posicional, acompanha o ângulo calculado a cada etapa.

- **Parâmetro** — `pin` seleciona a porta.
- **Retorno** — Um `int16_t` com o ângulo arredondado em graus ou o percentual de giro com sinal. O valor `INT16_MIN` indica que não há comando válido com perfil.

```cpp
int16_t posicao = expander.servoRead(EX2);
if (posicao != INT16_MIN) Serial.println(posicao);
```

#### `servoReadUs(uint8_t pin)`

Consulta a largura programada para o pulso, inclusive quando `servoWriteUs()` foi utilizado sem perfil.

- **Parâmetro** — `pin` seleciona a porta.
- **Retorno** — Um `uint16_t` com a largura em microssegundos. Zero indica ausência de pulso de servo.
- **Exemplo de uso** — `uint16_t pulso = expander.servoReadUs(EX2);`

#### `servoIsMoving(uint8_t pin)`

Permite acompanhar um comando sem interromper o restante do programa.

- **Parâmetro** — `pin` seleciona a porta.
- **Retorno**
  - No modo posicional, retorna `true` enquanto a trajetória calculada tiver etapas pendentes.
  - No giro contínuo, retorna `true` enquanto houver uma ordem de giro diferente de zero. Após `servoWriteUs()`, compara o pulso ativo com o neutro.
  - Sem movimento programado, retorna `false`.

**Dica de uso** — As consultas refletem o comando gerado pelo ESP32. O eixo pode continuar se deslocando depois do fim da trajetória calculada. Uma ordem direta a 100% pode devolver `false` imediatamente. Para confirmar a posição física, é necessário um sensor.

#### `servoAttached(uint8_t pin)`

Verifica se existe um perfil associado à porta, mesmo antes do primeiro comando de posição.

- **Parâmetro** — `pin` seleciona a porta.
- **Retorno** — `true` para uma porta configurada e `false` para uma porta sem perfil. A consulta independe da presença física do servo.
- **Exemplo de uso** — `if (expander.servoAttached(EX2)) expander.servoWrite(EX2, 90);`

#### `servoDetach(uint8_t pin)`

Interrompe os pulsos, solicita LOW e libera a porta para outra função. A alimentação do servo permanece conectada.

- **Parâmetro** — `pin` seleciona a porta.
- **Retorno** — `true` quando o perfil é liberado após a confirmação da escrita. Retorna `false` se a porta não tiver perfil ou se a escrita não for confirmada.

| Objetivo em um servo de giro contínuo | Chamada | Perfil após o comando |
| --- | --- | --- |
| Manter o sinal de neutro | `expander.servoWrite(EX3, 0);` | Mantido |
| Suspender os pulsos | `expander.servoWriteUs(EX3, 0);` | Mantido |
| Reutilizar a porta | `expander.servoDetach(EX3);` | Removido |


---

### Controle de Motores

Cada motor DC utiliza duas entradas da ponte H. A classe identifica até quatro pares pelo parâmetro `motorID`, de 0 a 3. A ponte H integrada à ES32Lab atende a dois motores.

| Motor na placa | `motorID` sugerido | `controlPin1` | `controlPin2` |
| --- | ---: | --- | --- |
| Primeiro motor | 0 | `EX4` | `EX5` |
| Segundo motor | 1 | `EX6` | `EX7` |

Ao usar os dois motores da placa, reserve `EX4` a `EX7` para a ponte H. As demais portas podem receber outros comandos, como o sinal de um servo em `EX2`. Utilize uma alimentação adequada para os motores.

#### `motorBegin(uint8_t motorID, uint8_t controlPin1, uint8_t controlPin2)`

Associa um par de saídas ao motor e inicia as duas em LOW.

- **Parâmetros**
  - `motorID` identifica o motor, de 0 a 3.
  - `controlPin1` e `controlPin2` selecionam duas portas distintas e disponíveis.
- **Retorno** — `true` se o par foi configurado. Retorna `false` se o identificador ou as portas forem inválidos, se houver conflito de uso ou se a inicialização falhar.

```cpp
if (!expander.motorBegin(0, EX4, EX5)) return;
if (!expander.motorBegin(1, EX6, EX7)) return;
```

#### `motorRotationA(uint8_t motorID, uint8_t speed)`

Comanda o giro no sentido A. No mapeamento padrão, a primeira porta fica em LOW e o comando de velocidade é aplicado à segunda.

- **Parâmetros** — `motorID` seleciona o motor e `speed` define o duty de 0 a 100%. Zero solicita a parada.
- **Retorno** — O método é `void`.
- **Exemplo de uso** — `expander.motorRotationA(0, 60);`

#### `motorRotationB(uint8_t motorID, uint8_t speed)`

Comanda o giro no sentido B. No mapeamento padrão, o comando de velocidade é aplicado à primeira porta e a segunda fica em LOW.

- **Parâmetros** — `motorID` seleciona o motor e `speed` define o duty de 0 a 100%. Zero solicita a parada.
- **Retorno** — O método é `void`.
- **Exemplo de uso** — `expander.motorRotationB(1, 60);`

#### `motorStop(uint8_t motorID)`

Solicita LOW nas duas entradas da ponte H e mantém o par associado ao motor.

- **Parâmetro** — `motorID` identifica o motor.
- **Retorno** — O método é `void`.
- **Exemplo de uso** — `expander.motorStop(0);`

#### `invertMotorCommands(uint8_t motorID)`

Troca os sentidos A e B para os próximos comandos daquele motor. Uma segunda chamada restaura o mapeamento anterior. Essa opção é útil quando os motores das rodas estão montados em posições espelhadas.

- **Parâmetro** — `motorID` identifica o motor.
- **Retorno** — O método é `void`.
- **Exemplo de uso** — `expander.invertMotorCommands(1);`

#### `invertMotorStatus(uint8_t motorID)`

Consulta o mapeamento dos sentidos de rotação.

- **Parâmetro** — `motorID` identifica o motor.
- **Retorno** — `true` indica comandos invertidos. O valor `false` indica o mapeamento original ou um identificador inválido.
- **Exemplo de uso** — `bool invertido = expander.invertMotorStatus(1);`

#### `setMotorFrequency(uint8_t motorID, uint8_t frequency)`

Define a frequência para o próximo comando de rotação. Cada motor possui sua própria configuração.

- **Parâmetros**
  - `motorID` identifica o motor.
  - `frequency` indica a frequência em hertz. Use de 1 a 200 Hz. O padrão é 20 Hz. O valor zero solicita a parada na próxima ordem de rotação.
- **Retorno** — O método é `void`.

```cpp
expander.setMotorFrequency(0, 20);
expander.motorRotationA(0, 50);
```

#### `getMotorFrequency(uint8_t motorID)`

Consulta a frequência escolhida para o motor.

- **Parâmetro** — `motorID` identifica o motor.
- **Retorno** — Um `uint8_t` com a frequência configurada em hertz. Um identificador inválido retorna zero.

Para calcular a frequência nominal considerando a velocidade desejada, combine a consulta com `pwmEffectiveFrequency()`.

```cpp
uint8_t pedido = expander.getMotorFrequency(0);
uint16_t nominal = ES_PCF8574::pwmEffectiveFrequency(50, pedido);
```


---


### Consulta de Contadores

As duas consultas retornam valores acumulados desde a criação do objeto. Para acompanhar um intervalo, guarde o valor inicial e subtraia-o da próxima leitura.

#### `pwmErrorCount()`

Consulta as ocorrências de falha em leituras e escritas do expansor e na programação do temporizador.

- **Retorno** — Um `uint32_t` com o total de ocorrências. Os endereços ausentes durante `scanI2C()` ficam fora da contagem.
- **Exemplo de uso** — `uint32_t erros = expander.pwmErrorCount();`

#### `pwmOverrunCount()`

Consulta quantas vezes um canal precisou tratar duas ou mais transições vencidas ou descartar um ciclo de servo por atraso.

- **Retorno** — Um `uint32_t` com o total de ocorrências acumuladas.
- **Exemplo de uso** — `uint32_t atrasos = expander.pwmOverrunCount();`


---


## Exemplo de Uso com Servomotor Posicional

Este programa alterna a posição de um servo em `EX2` entre 45° e 135°. O percurso de ida usa os 40% guardados por `servoSetSpeed()`. Na volta, `servoWrite()` aplica 80% apenas àquela ordem. A próxima ida volta a utilizar 40%.

A classe `ES_TimeInterval` mantém um intervalo mínimo de dois segundos entre as ordens. A consulta `servoIsMoving()` permite aguardar o fim de uma trajetória sem bloquear o restante do programa.

```cpp
#include <Arduino.h>
#include <ES32Lab.h>

ES_PCF8574 expander(0x20);
ES_TimeInterval intervalo;
bool pronto = false;
bool ida = true;

void setup() {
    Serial.begin(115200);

    // Configure EX2 and set the initial position. | Configura EX2 e a posição inicial.
    if (!expander.servoBegin(EX2, SERVO_TOWERPRO_MG996R_180) ||
        !expander.servoWrite(EX2, 45) ||
        !expander.servoSetSpeed(EX2, 40)) {
        Serial.println("Falha ao configurar o servo.");
        return;
    }

    intervalo.resetMillis();
    pronto = true;
}

void loop() {
    if (!pronto || expander.servoIsMoving(EX2)) return;
    if (!intervalo.intervalMillis(2000)) return;

    if (ida) {
        // Use the saved speed. | Usa a velocidade de 40% configurada no setup().
        pronto = expander.servoWrite(EX2, 135);
    } else {
        // Override speed once. | Aplica 80% somente no retorno.
        pronto = expander.servoWrite(EX2, 45, 80);
    }

    if (pronto) ida = !ida;
    else Serial.println("Comando de servo recusado.");
}
```


---


## Exemplos Oficiais

Na Arduino IDE, abra **Arquivo > Exemplos > ES32Lab**. No PlatformIO, consulte a pasta `examples` da biblioteca.

- [Exemplos da classe ES_PCF8574](https://github.com/ESDeveloperBR/ES32Lab/tree/main/examples/i2C_Expander) com leitura digital, botões e controle de motores.
- [Controle individual de PWM](https://github.com/ESDeveloperBR/ES32Lab/blob/main/examples/i2C_Expander/i2C_pwm/i2C_pwm.ino) em `EX0` e `EX1`.
- O exemplo `examples/i2C_Expander/i2C_pwmMask/i2C_pwmMask.ino` utiliza um grupo de saídas.
- O exemplo `examples/i2C_Servo/i2C_Servo.ino` combina um servo posicional em `EX2` com um servo de giro contínuo em `EX3`.

---

| [Índice de classes contidas na LIB ES32Lab](https://github.com/ESDeveloperBR/ES32Lab#classes-disponíveis) |
| :------: |
