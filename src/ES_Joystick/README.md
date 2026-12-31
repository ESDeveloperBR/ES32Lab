| [Índice de classes contidas na LIB ES32Lab](../../README.md#classes-disponíveis) |
| :------: |

---

# Documentação da Classe ES_Joystick

A classe `ES_Joystick` conecta controles Bluetooth à ES32Lab para que uma pessoa possa operar uma aplicação por meio de setas, botões, alavancas e sensores. Você pode navegar em um menu, ajustar a velocidade de um robô ou acompanhar uma operação pelo display.

A classe reconhece o perfil automaticamente e apresenta comandos comuns aos controles compatíveis. Por exemplo, uma aplicação pode usar [`justPressed(ES_Joystick::BUTTON1)`](#justpressed) para confirmar uma opção. O usuário pressiona X no MOCUTE-032 ou no PS4, ou toca em um dos dois botões redondos do TCQI.

| [MOCUTE-032](docs/README.md#mocute-032) | [TCQI](docs/README.md#tcqi) | [PS4](docs/README.md#ps4) |
| :---: | :---: | :---: |
| [![Mini MOCUTE com analógico](docs/images/mocute-032-128.webp)](docs/README.md#mocute-032) | [![Mini TCQI com setas em anel](docs/images/tcqi-128.webp)](docs/README.md#tcqi) | [![Controle compatível com PS4](docs/images/ps4-compativel-128.webp)](docs/README.md#ps4) |
| Analógico em GAME e setas em KEY | Quatro setas e uma ação por toque | Dois analógicos, gatilhos e recursos adicionais |

**Primeira vez aqui?** [Conecte o controle](#como-parear-o-controle) e [acompanhe os acionamentos no Monitor Serial](#primeiro-programa). Para conferir as funções do seu controle pelo display, consulte o [guia do Joystick-Diagnostics](../../examples/Joystick/Joystick-Diagnostics/README.md).

### **Principais Recursos**

- **Reconhecimento automático.** Troque de controle sem escolher o modelo no código.
- **Pareamentos.** Consulte a [lista de controles](#pairing), [bloqueie um aparelho](#block) ou [remova o pareamento](#forget) pelo [Monitor Serial](../../examples/Joystick/README.md#joystick-pairingmanager).
- **Bateria do PS4.** Consulte a [porcentagem estimada](#batterylevel) e acompanhe o [estado de recarga](#battery).
- **Entrada comum.** Leia [setas](#direction), [botões](#pressed), [toques individuais](#justpressed), [analógicos e gatilhos](#input).
- **Ajustes por controle.** [Calibre o centro](#calibração-dos-analógicos-e-botões), remapeie ações e [salve o perfil](#savecalibration).
- **Recursos do PS4.** Acompanhe [dois dedos](#touch), [aceleração e giro](#motion), controle [luz](#setrgb), [vibração](#vibrate) e [bipes](#tone) e meça a [atividade do microfone do headset](#microphone).
- **Vários controles.** Acompanhe [até quatro controles](#mais-de-um-controle) ou use um [painel pronto no display](dashboards/README.md).

> A classe **ES_Joystick 0.26.0** integra a **ES32Lab 0.16.0** para o ESP32 original. Veja [o que mudou](CHANGELOG.md#0260). A biblioteca escolhe automaticamente como se comunicar com o Bluetooth conforme a versão do pacote de placas **esp32**. Consulte as [versões de referência](CHANGELOG.md#0240).

---

## Índice

1. [Classes Utilizadas](#classes-utilizadas)
2. [Como parear o controle](#como-parear-o-controle)
3. [Primeiro programa](#primeiro-programa)
    - [Como ler a referência](#como-ler-a-referência) · [Compatibilidade por recurso](#compatibilidade-por-recurso)
4. [Construtor](#construtor)
    - [`ES_Joystick()`](#es_joystick)
5. [Configuração no setup()](#configuração-no-setup)
    - [`begin()`](#begin)
6. [Atualização no loop()](#atualização-no-loop)
    - [`update()`](#update) · [`updateBatch()`](#updatebatch) · [`disconnect()`](#disconnect)
7. [Conexão e identificação](#conexão-e-identificação)
    - [`connected()`](#connected) · [`phase()`](#phase) · [`status()`](#status) · [`name()`](#name) · [`model()`](#model) · [`mode()`](#mode) · [`modeConfirmed()`](#modeconfirmed) · [`player()`](#player) · [`deviceId()`](#deviceid)
8. [Gerenciamento de pareamentos](#gerenciamento-de-pareamentos)
    - [`pairingId()`](#pairingid) · [`pairingCapacity()`](#pairingcapacity) · [`pairing()`](#pairing) · [`block()`](#block) · [`unblock()`](#unblock) · [`forget()`](#forget) · [`forgetAll()`](#forgetall) · [`pairingStatus()`](#pairingstatus)
9. [Estado de entrada e constantes](#estado-de-entrada-e-constantes)
    - [`input()`](#input) · [Mapa de botões](#mapa-de-botões)
10. [Direções e analógicos](#direções-e-analógicos)
    - [`x()`](#x) · [`y()`](#y) · [`direction()`](#direction) · [`up()`](#up) · [`down()`](#down) · [`left()`](#left) · [`right()`](#right)
11. [Botões e eventos](#botões-e-eventos)
    - [`pressed()`](#pressed) · [`button1()`](#button1) · [`button2()`](#button2) · [`button3()`](#button3) · [`button4()`](#button4) · [`start()`](#start) · [`justPressed()`](#justpressed) · [`justReleased()`](#justreleased)
12. [Calibração dos analógicos e botões](#calibração-dos-analógicos-e-botões)
    - [`rawAxes()`](#rawaxes) · [`calibration()`](#calibration) · [Campos do perfil](#campos-do-perfil) · [`setCalibration()`](#setcalibration) · [`setDeadZone()`](#setdeadzone) · [`resetCalibration()`](#resetcalibration) · [`saveCalibration()`](#savecalibration) · [`eraseCalibration()`](#erasecalibration) · [`calibrationLoaded()`](#calibrationloaded) · [Coleta de centro e alcance](#coleta-de-centro-e-alcance)
13. [Recursos disponíveis no controle](#recursos-disponíveis-no-controle)
    - [`capability()`](#capability) · [`setCapability()`](#setcapability)
14. [Cores e barra de luz](#cores-e-barra-de-luz)
    - [`playerColor()`](#playercolor) · [`resetPlayerColor()`](#resetplayercolor) · [`autoRGB()`](#autorgb) · [`setRGB()`](#setrgb)
15. [Vibração](#vibração)
    - [`vibrate()`](#vibrate) · [`stopVibration()`](#stopvibration) · [`leftMotor()`](#leftmotor) · [`rightMotor()`](#rightmotor)
16. [Som no alto-falante](#som-no-alto-falante)
    - [`tone()`](#tone) · [`noTone()`](#notone) · [`toneActive()`](#toneactive)
17. [Bateria do PS4](#bateria-do-ps4)
    - [`batteryLevel()`](#batterylevel) · [`battery()`](#battery)
18. [Touchpad e sensores de movimento](#touchpad-e-sensores-de-movimento)
    - [`touch()`](#touch) · [`motion()`](#motion) · [`requestExtendedReport()`](#requestextendedreport) · [Leitura direta de relatórios](#leitura-direta-de-relatórios)
19. [Microfone do headset](#microfone-do-headset)
    - [`startMicrophoneTest()`](#startmicrophonetest) · [`microphone()`](#microphone) · [`stopMicrophoneTest()`](#stopmicrophonetest)
20. [Busca de controles e Wi-Fi](#busca-de-controles-e-wi-fi)
    - [`pauseDiscovery()`](#pausediscovery) · [`resumeDiscovery()`](#resumediscovery) · [`discoveryPaused()`](#discoverypaused) · [`discoveryActive()`](#discoveryactive) · [`setDiscoveryMode()`](#setdiscoverymode) · [`discoveryMode()`](#discoverymode)
21. [Diagnóstico da fila de entrada](#diagnóstico-da-fila-de-entrada)
    - [`packets()`](#packets) · [`queueCount()`](#queuecount) · [`queuePeak()`](#queuepeak) · [`queueCapacity()`](#queuecapacity) · [`dropped()`](#dropped) · [`rejected()`](#rejected)
22. [Mais de um controle](#mais-de-um-controle)
23. [Exemplos e painéis](#exemplos-e-painéis)
24. [Documentação relacionada](#documentação-relacionada)

---

## Classes Utilizadas

Para começar, [instale a ES32Lab](../../README.md#instalação) com a dependência `TFT_eSPI_ES32Lab`. A classe já vem no pacote. Se você usava a ES_Joystick avulsa, mova a pasta antiga para fora das pastas de bibliotecas. No PlatformIO, retire também a dependência avulsa de `lib_deps`. Assim o compilador encontra uma única implementação.

- [`ES_Joystick`](ES_Joystick.h) reúne a conexão, a leitura e os comandos do controle. Crie um objeto por controle que você pretende usar simultaneamente.
- [`ES_TimeInterval`](../ES_TimeInterval/README.md) faz parte da ES32Lab. A biblioteca usa essa classe para acompanhar intervalos de tempo. Ela também permite desenhar a tela com menos frequência sem interromper a leitura dos botões.
- `Print` é a interface do Arduino que permite enviar mensagens para o Monitor Serial com [`begin(&Serial)`](#begin).
- [`UniversalPanel`](dashboards/README.md) é opcional. Ele mostra o modelo detectado e os comandos recebidos na tela da ES32Lab. No `setup()`, chame [`panel.begin()`](dashboards/README.md#begin) uma vez para preparar o display. O painel [desmarca o cartão microSD automaticamente](dashboards/README.md#como-o-painel-prepara-o-display). Para iniciar a comunicação Bluetooth, use [`joystick.begin()`](#begin).

Para ler o controle, basta incluir o [cabeçalho da ES32Lab](../ES32Lab.h).

```cpp
#include <Arduino.h>
#include <ES32Lab.h>
```

Os programas anteriores podem manter [`#include <ES_Joystick.h>`](../ES_Joystick.h). Para usar o painel, acrescente [`#include <UniversalPanel.h>`](../UniversalPanel.h). Esses cabeçalhos estão na própria ES32Lab.

Se o seu programa também atende outras placas, inclua `ES32Lab.h` e proteja o código do controle com `#if ES32LAB_HAS_JOYSTICK` e `#endif`. A [verificação de compatibilidade](core/Support.h) habilita a classe no ESP32 original com ESP-IDF 4.4 ou com a família 5.x a partir de 5.1.

[Voltar ao índice](#índice)

---

## Como parear o controle

Comece com um controle ligado por vez. Deixe o Bluetooth do celular desconectado desse controle e desligue outras placas que possam reconectar a ele. O pareamento é direto com a ES32Lab. O cabo USB liga a placa ao computador.

| Controle | Primeira conexão com a placa | Para reconectar | Como conferir |
| --- | --- | --- | --- |
| [MOCUTE-032](docs/README.md#mocute-032) | Coloque em **GAME**. Segure **START** até o LED piscar e solte. Toque em **X** se aparecer “Toque X no Mini”. | Ligue com **START**. | Mova o analógico e aperte X. |
| [TCQI](docs/README.md#tcqi) | Passe a chave para **ON**. Segure o controle com as setas à esquerda. | Passe para **OFF**, aguarde a desconexão e volte a **ON**. | Toque na seta direita e no botão avulso. |
| [PS4](docs/README.md#ps4) | Com o controle desligado e sem cabo, segure **SHARE + PS** até a barra piscar rapidamente. Solte os dois. | Toque em **PS**. Se mudou de placa, repita **SHARE + PS**. | Teste as setas e X. |

Para trocar de modelo com a configuração inicial, desligue o primeiro controle e espere “Procurando...” antes de ligar o próximo. Se houver dificuldade, veja [como resolver problemas de conexão](docs/README.md#dúvidas-de-pareamento).

Para impedir que um controle volte a operar esta placa, use o [bloqueio](#block). Se quiser apenas refazer o pareamento, use [`forget()`](#forget). No exemplo [Joystick-PairingManager](../../examples/Joystick/README.md#joystick-pairingmanager), envie os comandos pelo Monitor Serial e acompanhe o resultado no display.

[Voltar ao índice](#índice)

---

## Primeiro programa

O programa informa o nome do controle ao conectar e registra cada confirmação com B1. Ao pressionar a seta direita, você verá “Direita”. Abra o Monitor Serial a **115200** para acompanhar as mensagens. Para conferir a troca de modelo, desligue um controle e ligue outro sem reiniciar a placa. O contador `activations` pertence à aplicação e conserva o total.

```cpp
#include <Arduino.h>
#include <ES32Lab.h>

ES_Joystick joystick; // One control channel | Um canal de controle
uint32_t activations = 0;

void setup() {
    Serial.begin(115200);
    if (!joystick.begin()) {
        Serial.println("Falha ao iniciar o Bluetooth");
        return;
    }
    Serial.println("Ligue o controle");
}

void loop() {
    // Keep searching even when disconnected | Continue buscando mesmo sem controle
    const auto previous = joystick.phase();
    joystick.update();
    if (joystick.phase() != previous) {
        Serial.println(joystick.status());
        if (joystick.connected()) Serial.println(joystick.name());
    }
    if (!joystick.connected()) return;

    // Count each press once | Conte uma vez por toque
    if (joystick.justPressed(ES_Joystick::BUTTON1)) {
        ++activations;
        Serial.print("Acionamentos = ");
        Serial.println(activations);
    }
    if (joystick.justPressed(ES_Joystick::RIGHT)) Serial.println("Direita");
}
```

Segure X e solte. Nos controles que informam a duração da pressão, o contador aumenta uma única vez. No TCQI, cada toque envia um pulso breve. Para ver também quando o botão é solto, abra [Joystick-ButtonCounter](../../examples/Joystick/README.md#joystick-buttoncounter).

### Como ler a referência

Nas próximas seções, **Sintaxe** mostra como a classe define o método. Para experimentar no programa acima, use o trecho de **Exemplo**. Os exemplos de leitura entram no `loop()`, depois de `joystick.update()`. Experimente um de cada vez e evite imprimir a mesma mensagem em todas as voltas do programa.

| Quando encontrar | Como interpretar |
| --- | --- |
| `joystick.` | O comando vale para o controle associado ao objeto. Troque `joystick` pelo nome do seu objeto. |
| `ES_Joystick::` | Permite usar nomes definidos pela classe, como `BUTTON1`, ou chamar um método compartilhado, como `pauseDiscovery()`. |
| `bool` | O resultado pode ser verdadeiro (`true`) ou falso (`false`). Você pode usá-lo em um `if`. |
| `void` | O método executa uma ação sem devolver um valor. |
| `uint8_t`, `uint16_t`, `uint32_t` | Números inteiros sem sinal de 8, 16 ou 32 bits. Por exemplo, uma cor usa valores de 0 a 255 em cada canal. |
| `const` e `&` em um retorno | A referência permite consultar os dados do objeto. Use `auto estado = joystick.input();` para guardar uma cópia. |
| Dois usos do mesmo nome | Os parâmetros indicam qual forma usar. Por exemplo, `playerColor()` consulta a cor e `playerColor(255, 0, 0)` escolhe vermelho. |

### Compatibilidade por recurso

Use a tabela para escolher as entradas e saídas da aplicação. Em cada método, **Compatibilidade** indica em quais controles a função tem efeito e quais condições precisam estar presentes. As posições dos botões seguem o [mapeamento de fábrica](#mapa-de-botões).

| Recurso | MOCUTE-032 | TCQI | PS4 |
| --- | --- | --- | --- |
| [Consultar, bloquear, liberar e esquecer](#gerenciamento-de-pareamentos) | Sim | Sim, pelo endereço BLE | Sim |
| [Setas](#direction) e [confirmação B1](#button1) | GAME e KEY | Pulsos curtos | Direcional e X |
| [B2 a B4](#button2) e [START](#start) | A, iOS, triângulo e START | Indisponíveis | Círculo, quadrado, triângulo e OPTIONS |
| [Posição proporcional](#x) | Um analógico em GAME | Indisponível | Dois analógicos |
| [Gatilhos L2 e R2](#input) | Indisponíveis | Indisponíveis | Botão e curso de 0 a 255, conforme o controle |
| [Leitura da chave GAME/KEY](#mode) | Sim | Indisponível. A chave apenas liga e desliga o controle. | Indisponível |
| [Troca de ações e perfil salvo](#setcalibration) | GAME e KEY | Indisponível | Sim |
| [Ajuste da zona morta](#setdeadzone) | GAME | Indisponível | Dois analógicos |
| [Cor de identificação](#playercolor) | Display | Display | Display e barra RGB compatível |
| [Vibração](#vibrate) e [bipe](#tone) | Indisponíveis | Indisponíveis | Dependem dos motores e do alto-falante |
| [Bateria e recarga](#bateria-do-ps4) | Indisponíveis | Indisponíveis | Dependem dos dados fornecidos no relatório Bluetooth completo. |
| [Toque](#touch), [movimento](#motion) e [microfone](#microphone) | Indisponíveis | Indisponíveis | Exigem os dados correspondentes. Para o microfone, use um headset. |

**Como escolher a leitura.** Para confirmar um item de menu, use [`justPressed()`](#justpressed). Para manter um comando ativo, consulte [`pressed()`](#pressed) em um controle que informa a duração da pressão. Para dosar o movimento de um robô, use [`x()`](#x) e [`y()`](#y) em uma alavanca proporcional.

O guia considera a [configuração padrão da biblioteca](core/Config.h). Se você usa uma edição personalizada, confira os recursos habilitados. Desativar a calibração remove os métodos de ajuste, de leitura bruta e de consulta de capacidades. A leitura da bateria, a leitura tátil, os sensores e o microfone também dependem dos respectivos módulos do PS4. Em um controle genérico, confira a resposta física de cada componente no [diagnóstico](../../examples/Joystick/Joystick-Diagnostics/README.md).

[Voltar ao índice](#índice)

---

## Construtor

### `ES_Joystick()`

Cria o objeto que acompanha uma conexão Bluetooth. Esse objeto guarda a última leitura, a anterior e os dados usados para identificar mudanças. Uma aplicação que troca de controle ao longo do uso pode manter uma única instância.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
ES_Joystick();
```

#### Parâmetros

Nenhum.

#### Retorno

O construtor cria a instância. Ele não tem tipo de retorno. Cada posição requer uma instância própria, criada sem copiar outra.

#### Exemplo

```cpp
// Keep the same object between readings | Mantenha o mesmo objeto entre leituras
ES_Joystick joystick;
```

#### Observações

Declare o objeto antes de `setup()`. Criá-lo dentro de `loop()` faria a aplicação perder o histórico necessário para distinguir um novo toque de um botão que continua pressionado.

**Métodos relacionados** · [`begin()`](#begin) · [`player()`](#player) · [`input()`](#input)

[Voltar ao índice](#índice)

---

## Configuração no `setup()`

### `begin()`

Prepara a comunicação Bluetooth e reserva uma posição para o objeto, como J1. A busca e a identificação prosseguem à medida que a aplicação processa as leituras. Use a mesma tarefa para iniciar e atualizar todos os objetos. Chame este método antes de iniciar outro serviço Bluetooth na placa.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
bool begin(Print* diagnostics = nullptr);
```

#### Parâmetros

`diagnostics` (`Print*`, opcional) recebe o destino das mensagens do Bluetooth. O padrão `nullptr` mantém essas mensagens desligadas. Para vê-las no Monitor Serial, chame `Serial.begin(115200)` antes e passe `&Serial`.

#### Retorno

`bool`. `true` indica que a inicialização foi aceita. `false` pode indicar posições esgotadas, falta de memória ou erro ao iniciar o rádio. Acompanhe a conexão com `connected()`. O rádio deve estar livre ao iniciar a classe. Se outro serviço Bluetooth já estiver ativo, como `BluetoothSerial`, a inicialização pode falhar.

#### Exemplo

```cpp
// Enable connection messages after Serial.begin(115200) | Ative as mensagens após Serial.begin(115200)
if (!joystick.begin(&Serial)) Serial.println("Falha ao iniciar");
```

#### Observações

Chame uma vez em `setup()`. Se quiser ver as mensagens de conexão, abra a serial antes da primeira chamada. Chamar novamente no mesmo objeto conserva a posição e a saída de diagnóstico escolhidas inicialmente.

**Métodos relacionados** · [`update()`](#update) · [`connected()`](#connected) · [`status()`](#status)

[Voltar ao índice](#índice)

---

## Atualização no `loop()`

Escolha **uma** das duas formas abaixo por controle em cada passagem pelo `loop()`. Continue chamando a função de leitura mesmo durante a busca. Se o programa desenha uma tela devagar, prefira a leitura em lote.

### `update()`

Dá andamento à conexão e processa, no máximo, um pacote da fila sem ficar esperando a chegada de outro. Compara a leitura atual com a anterior para indicar quando redesenhar uma tela ou tratar um comando novo.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
bool update();
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` indica mudança na sessão, nas entradas ou nos contatos no touchpad. Pode devolver `false` quando apenas as leituras de movimento ou de voz mudam.

#### Exemplo

```cpp
// Read first, then handle the command | Leia primeiro e depois trate o comando
joystick.update();
if (joystick.justPressed(ES_Joystick::BUTTON1)) Serial.println("Confirmar");
```

#### Observações

Chame mesmo com a conexão em espera. Para uma operação contínua, consulte o estado após a chamada mesmo se o retorno for `false`. Uma alavanca mantida na mesma posição pode continuar ativa sem produzir uma mudança. Em aplicações com várias posições, J1 conduz a busca e o atendimento ao TCQI mesmo sem um controle em J1.

**Métodos relacionados** · [`updateBatch()`](#updatebatch) · [`justPressed()`](#justpressed) · [`input()`](#input) · [`motion()`](#motion)

### `updateBatch()`

Processa, em ordem de chegada, vários pacotes que já estão na fila. A cada relatório válido, chama uma função da aplicação com o estado daquele instante. Assim, um toque e sua soltura podem ser reconhecidos antes do próximo desenho no display.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
template<class Handler> size_t updateBatch(size_t maxReports, Handler&& onEvent);
```

#### Parâmetros

- `maxReports` (`size_t`) limita o número de pacotes examinados na chamada. Com zero, a função não processa a fila.
- `onEvent` é a função chamada para cada evento. Recebe o controle por referência de leitura (`const ES_Joystick&`) e o tipo do evento (`ES_Joystick::BatchEvent`).
- Em `SESSION`, confira a nova fase da conexão. Em `REPORT`, leia os comandos, inclusive se o estado recebido for idêntico ao anterior.

#### Retorno

`size_t`. Quantidade de eventos `REPORT` entregues. Um pacote ignorado consome parte do limite. Uma mudança de sessão limpa a entrada, gera `SESSION` e encerra o lote.

#### Exemplo

```cpp
// Check each report before refreshing the display | Confira cada relatório antes de atualizar a tela
joystick.updateBatch(8, [](const ES_Joystick& pad, ES_Joystick::BatchEvent event) {
    if (event == ES_Joystick::BatchEvent::REPORT && pad.justPressed(ES_Joystick::BUTTON1)) {
        Serial.println("B1");
    }
});
```

#### Observações

Leia cada evento dentro da função recebida. Ao fim do lote, o último estado pode já indicar que o botão foi solto. Evite chamar `update()` ou `updateBatch()` dentro dessa função. Deixe operações demoradas para depois do lote.

**Métodos relacionados** · [`update()`](#update) · [`queueCount()`](#queuecount) · [`justPressed()`](#justpressed) · [`justReleased()`](#justreleased)

Evite chamar `update()` ou `updateBatch()` de dentro da função que recebe o evento. Veja [Joystick-BatchInput](../../examples/Joystick/README.md#joystick-batchinput).

### `disconnect()`

Solicita o fim da conexão do controle atual. A posição continua reservada ao objeto e pode receber outro controle. A operação preserva o pareamento e os ajustes já gravados na placa.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
void disconnect();
```

#### Parâmetros

Nenhum.

#### Retorno

`void`. Sem valor de retorno.

#### Exemplo

```cpp
// Request once when closing the connection | Solicite uma vez ao encerrar a conexão
if (joystick.justPressed(ES_Joystick::BUTTON1)) joystick.disconnect();
```

#### Observações

O encerramento pode levar algumas atualizações. Faça o pedido uma vez e acompanhe a fase até a posição ficar livre. Se o controle continuar ligado, poderá se reconectar.

**Métodos relacionados** · [`phase()`](#phase) · [`connected()`](#connected) · [`block()`](#block) · [`forget()`](#forget)

[Voltar ao índice](#índice)

---

## Conexão e identificação

Uma **posição** é uma vaga reservada pela aplicação, como J1. O **perfil** informa como interpretar os comandos de um modelo. O **cadastro** identifica um controle específico na memória da placa. Ao desligar um PS4 e conectar um TCQI no lugar dele, a posição continua sendo J1, o perfil muda e o TCQI passa a fornecer os comandos disponíveis.

### `connected()`

Indica quando a aplicação já pode usar os comandos deste controle. Durante a busca, a abertura da conexão e a identificação, o retorno permanece falso. Depois de atualizar o objeto, use essa consulta para decidir se deve processar uma entrada.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
bool connected() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` na fase `CONNECTED`.

#### Exemplo

```cpp
// Skip input handling until the controller is ready | Aguarde o controle ficar pronto antes de tratar comandos
if (!joystick.connected()) return;
```

#### Observações

Se a conexão cair, interrompa na própria aplicação qualquer ação que dependia de um comando mantido. Uma desconexão limpa o estado sem gerar um evento de soltura para cada botão.

**Métodos relacionados** · [`phase()`](#phase) · [`status()`](#status) · [`justReleased()`](#justreleased)

### `phase()`

Informa em qual etapa está a comunicação. É útil para mostrar uma mensagem apenas quando a situação muda e para distinguir a espera por um controle de uma falha na inicialização do Bluetooth.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
Phase phase() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`ES_Joystick::Phase`. Os valores estão na tabela abaixo.

#### Exemplo

```cpp
// Check the connection state in your application | Confira o estado da conexão na aplicação
if (joystick.phase() == ES_Joystick::Phase::ERROR) Serial.println("Erro Bluetooth");
```

#### Observações

Compare o valor com as constantes de `ES_Joystick::Phase` da tabela abaixo. Durante `IDENTIFYING`, o MOCUTE pode precisar do primeiro toque em X para concluir a identificação.

**Métodos relacionados** · [`status()`](#status) · [`connected()`](#connected) · [`begin()`](#begin)

| `ES_Joystick::Phase` | Significado |
| --- | --- |
| `STOPPED` | O objeto ainda não iniciou. |
| `SEARCHING` | A vaga aguarda um controle. A busca pode estar em pausa. |
| `CONNECTING` | A placa está abrindo a conexão Bluetooth. |
| `IDENTIFYING` | A placa aguarda os primeiros comandos para identificar o perfil. |
| `CONNECTED` | O programa já pode ler os comandos. |
| `ERROR` | A inicialização ou o rádio falhou. |

### `status()`

Fornece uma mensagem curta em português sobre a etapa da conexão. Use-a no Monitor Serial ou no cabeçalho de um painel para orientar a pessoa que está conectando o controle.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
const char* status() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`const char*`. Texto em português, como `"Procurando..."`, `"Toque X no Mini"` ou `"Conectado"`.

#### Exemplo

```cpp
// Show a message when the phase changes | Mostre uma mensagem quando a fase mudar
Serial.println(joystick.status());
```

#### Observações

Para evitar mensagens repetidas, mostre o texto quando `phase()` mudar. Para tomar decisões no programa, compare as constantes da fase. Assim, uma alteração na redação do texto não interfere na aplicação.

**Métodos relacionados** · [`phase()`](#phase) · [`name()`](#name) · [`connected()`](#connected)

### `name()`

Fornece o nome curto do perfil que a classe identificou. Use esse texto quando o usuário precisa saber qual controle está ligado, por exemplo na linha superior de um painel de operação.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
const char* name() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`const char*`. `"Auto"`, `"MOCUTE-032"`, `"TCQI"` ou `"PS4"`.

#### Exemplo

```cpp
// Display the detected controller profile | Exiba o perfil de controle identificado
Serial.println(joystick.name());
```

#### Observações

Dois controles do mesmo modelo podem mostrar o mesmo nome. Se for necessário diferenciá-los, mostre também a posição da conexão ou, no Bluetooth clássico, o cadastro local.

**Métodos relacionados** · [`model()`](#model) · [`deviceId()`](#deviceid) · [`player()`](#player)

### `model()`

Indica como a classe interpreta os comandos recebidos. Use essa informação quando a aplicação oferecer uma opção exclusiva de um perfil, como o teste dos motores de um controle compatível com PS4.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
Model model() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`ES_Joystick::Model`. `AUTO` antes da identificação, `MINI` para MOCUTE-032, `TCQI` ou `PS4`.

#### Exemplo

```cpp
// Offer a profile-specific option | Ofereça uma opção específica do perfil
if (joystick.model() == ES_Joystick::Model::PS4) Serial.println("Perfil PS4");
```

#### Observações

O perfil identifica o conjunto de comandos que a classe conhece. Para saber se um componente físico está presente e funciona, verifique o recurso na aplicação. Setas e B1 podem ser usados diretamente nos três modelos.

**Métodos relacionados** · [`name()`](#name) · [`capability()`](#capability) · [`button1()`](#button1)

### `mode()`

Mostra a posição da chave lateral interpretada a partir dos dados do MOCUTE-032. Em GAME, a alavanca permite dosar o deslocamento. Em KEY, os comandos direcionais representam posições digitais, úteis para navegar em menus.

**Compatibilidade** · MOCUTE-032 com chave GAME/KEY. Use este método para identificar a chave somente nesse perfil.

#### Sintaxe

```cpp
Mode mode() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`ES_Joystick::Mode`. `UNKNOWN`, `GAME` ou `KEY`.

#### Exemplo

```cpp
// Read the switch after identifying the MOCUTE | Consulte a chave após identificar o MOCUTE
if (joystick.mode() == ES_Joystick::Mode::KEY) Serial.println("Setas digitais");
```

#### Observações

Ao ligar ou mudar a chave, a indicação pode ser provisória. Mova a alavanca ou pressione um botão para confirmar. No PS4 e no TCQI, a chave GAME/KEY não existe e o modo fica em `UNKNOWN`.

**Métodos relacionados** · [`modeConfirmed()`](#modeconfirmed) · [`model()`](#model) · [`rawAxes()`](#rawaxes)

### `modeConfirmed()`

Indica se a classe já recebeu um comando que confirma o modo do MOCUTE-032. Ao mover a chave, o painel pode exibir uma indicação inicial e aguardar uma ação para confirmar a leitura.

**Compatibilidade** · MOCUTE-032 com chave GAME/KEY. Use este método para identificar a chave somente nesse perfil.

#### Sintaxe

```cpp
bool modeConfirmed() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` quando o modo está confirmado no estado de entrada.

#### Exemplo

```cpp
// Ask for input if the switch is still unconfirmed | Peça um comando se a chave ainda não foi confirmada
if (joystick.model() == ES_Joystick::Model::MINI && !joystick.modeConfirmed()) Serial.println("Mova o direcional");
```

#### Observações

Confira primeiro se `model()` é `Model::MINI`. No PS4 e no TCQI, a leitura de um relatório também pode marcar o estado como confirmado, mas esses perfis não têm a chave GAME/KEY.

**Métodos relacionados** · [`mode()`](#mode) · [`model()`](#model) · [`input()`](#input)

### `player()`

Retorna o número da posição que a aplicação reservou com `begin()`. Use esse número para associar uma linha do painel ou um canal de operação a cada objeto, independentemente do controle físico que estiver conectado.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
uint8_t player() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`uint8_t`. Zero antes de reservar, de 1 a 4 conforme a configuração.

#### Exemplo

```cpp
// Show the local connection slot | Exiba a posição local da conexão
Serial.println(joystick.player());
```

#### Observações

J1 e J2 identificam posições. Se o controle de J1 sair e outro ocupar o lugar, o novo controle usará J1 e a cor definida para essa posição. As demais posições continuam com os mesmos números.

**Métodos relacionados** · [`deviceId()`](#deviceid) · [`playerColor()`](#playercolor) · [`begin()`](#begin)

### `deviceId()`

Lê o número atribuído ao controle Bluetooth clássico pelo cadastro desta ES32Lab. Ele pode ajudar a distinguir aparelhos do mesmo modelo que se alternam na mesma posição. A identificação ocorre após o primeiro relatório válido.

**Compatibilidade** · MOCUTE-032 e PS4 por Bluetooth clássico. Para o TCQI, o retorno é sempre zero.

#### Sintaxe

```cpp
uint8_t deviceId() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`uint8_t`. De 1 a 12 para um cadastro clássico. Zero para o TCQI ou quando ainda não há número disponível.

#### Exemplo

```cpp
// Show the device number when available | Mostre o cadastro quando estiver disponível
if (joystick.deviceId()) Serial.println(joystick.deviceId());
```

#### Observações

A numeração pertence à placa e pode mudar após apagar cadastros ou usar outra ES32Lab. No TCQI, o valor zero é esperado mesmo com o controle conectado. Para confirmar a conexão, use `connected()`. Para administrar os três modelos pela mesma identificação, use [`pairingId()`](#pairingid).

**Métodos relacionados** · [`player()`](#player) · [`name()`](#name) · [`connected()`](#connected)

[Voltar ao índice](#índice)

---

## Gerenciamento de pareamentos

Ao terminar de usar um controle emprestado, você pode liberar a posição J1 ou impedir que esse aparelho volte a operar a ES32Lab. A escolha depende do que deve acontecer na próxima tentativa de conexão.

| Quero… | Use | O que esperar |
| --- | --- | --- |
| Liberar a posição agora | [`disconnect()`](#disconnect) | Encerra a conexão atual. O controle pode voltar a se conectar. |
| Impedir que o controle volte a operar a placa | [`block()`](#block) | Encerra a conexão. O bloqueio persiste mesmo após desligar a placa. |
| Permitir o uso novamente | [`unblock()`](#unblock) | Retira o bloqueio. Se o pareamento foi apagado, será necessário refazê-lo. |
| Refazer o pareamento de um controle | [`forget()`](#forget) | Esquece o aparelho na ES32Lab. Se estiver liberado, poderá ser pareado novamente. |
| Remover os pareamentos de todos os controles cadastrados | [`forgetAll()`](#forgetall) | Preserva outros dispositivos Bluetooth, as calibrações e os bloqueios. |

**Para experimentar sem escrever código**, abra [Joystick-PairingManager](../../examples/Joystick/README.md#joystick-pairingmanager) na Arduino IDE. No Monitor Serial a **115200**, envie `L`. Em uma linha como `#02 PS4 | cadastrado | liberado | J1`, `#02` identifica o controle na lista e `J1` indica qual posição ele ocupa agora. Se outro controle entrar em J1, ele terá seu próprio número na lista.

O [painel de pareamentos](../../examples/Joystick/README.md#como-ler-o-painel-de-pareamentos) mostra até três entradas no display. A marca `>` indica o controle escolhido para a próxima ação individual. Para conferir qual aparelho está conectado, toque em B1 e observe o contador no canto superior direito.

**Para usar no seu programa**, inicie a classe com [`begin()`](#begin). Faça um pedido por vez e acompanhe [`pairingStatus()`](#pairingstatus). No `loop()`, continue chamando [`update()`](#update) ou [`updateBatch()`](#updatebatch) para cada posição, inclusive J1 e as posições livres. J1 coordena o gerenciamento mesmo quando o controle escolhido está em J2, J3 ou J4.

Insira cada exemplo desta seção logo após `joystick.update()` no [primeiro programa](#primeiro-programa), **antes** de `if (!joystick.connected()) return;`. Assim, você também pode consultar a lista e liberar um controle desligado. Experimente um trecho por vez. Quando o exemplo pedir uma letra no Monitor Serial, envie a letra em maiúscula.

### `pairingId()`

Identifica o controle que ocupa a posição deste objeto. Use o número para localizá-lo na lista, por exemplo, quando dois PS4 têm a mesma aparência. Aperte B1 no controle que deseja identificar e veja qual número aparece no Monitor Serial.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
uint8_t pairingId() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`uint8_t`. De 1 a 12 para MOCUTE-032 e PS4. De 13 a 24 para TCQI. Zero quando ainda não há um número disponível.

#### Exemplo

```cpp
// Identify the controller that sent B1 | Identifique o controle que enviou B1
if (joystick.justPressed(ES_Joystick::BUTTON1)) {
    const uint8_t id = joystick.pairingId();
    if (id) Serial.println(id);
}
```

#### Observações

Para Bluetooth clássico, o número corresponde ao [`deviceId()`](#deviceid) após a primeira leitura válida. No TCQI, `deviceId()` continua valendo zero. Se já usava o TCQI antes da versão 0.25.0, conecte-o uma vez para que a classe possa registrá-lo. Um número liberado pode ser atribuído a outro controle. Confira a lista antes de usá-lo novamente.

**Métodos relacionados** · [`pairing()`](#pairing) · [`deviceId()`](#deviceid) · [`player()`](#player)

### `pairingCapacity()`

Informa até qual número a aplicação deve consultar ao percorrer a lista. Pode haver posições vazias entre dois cadastros. Para contar os aparelhos cadastrados, percorra toda a faixa e verifique o campo `registered` de cada entrada.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
static constexpr uint8_t pairingCapacity();
```

#### Parâmetros

Nenhum.

#### Retorno

`uint8_t`. O limite é 24 nesta versão. A quantidade de controles que podem operar ao mesmo tempo depende da [configuração das posições](#mais-de-um-controle).

#### Exemplo

```cpp
// Send C to count registered controllers | Envie C para contar os cadastrados
if (Serial.read() == 'C') {
    ES_Joystick::Pairing item;
    unsigned count = 0;
    for (uint8_t id = 1; id <= ES_Joystick::pairingCapacity(); ++id) {
        if (ES_Joystick::pairing(id, item) && item.registered) ++count;
    }
    Serial.println(count);
}
```

#### Observações

Os números de 1 a 12 são reservados aos controles Bluetooth clássicos. A faixa de 13 a 24 pertence aos controles Bluetooth de baixo consumo (BLE), como o TCQI. A memória de pareamento do Bluetooth da placa tem seu próprio limite. Se a faixa do modelo estiver cheia, um novo controle pode responder aos comandos e ainda assim ficar sem número. Confira também as entradas bloqueadas, que continuam ocupando sua posição na lista.

**Métodos relacionados** · [`pairing()`](#pairing) · [`pairingId()`](#pairingid) · [`player()`](#player)

### `pairing()`

Consulta uma entrada da lista mantida pela ES_Joystick nesta placa. Use a consulta mesmo com os controles desligados. A lista inclui os controles que a classe registrou e os bloqueios mantidos pelo usuário. Outros aparelhos Bluetooth pareados com a ES32Lab podem ficar fora dela.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
static bool pairing(uint8_t id, Pairing& out);
```

#### Parâmetros

- `id` é o número da entrada, de 1 até [`pairingCapacity()`](#pairingcapacity).
- `out` é uma variável do tipo `ES_Joystick::Pairing` que recebe os dados da entrada encontrada.

| Campo de `out` | O que informa |
| --- | --- |
| `id` | Número local da entrada. |
| `model` | Modelo reconhecido, como [`ES_Joystick::Model::PS4`](#model). |
| `player` | Posição atual. Zero se o controle estiver fora das posições em uso. |
| `registered` | `true` quando o cadastro está presente. |
| `blocked` | `true` quando a classe impede o uso desse endereço Bluetooth. |

#### Retorno

`bool`. `true` se encontrou a entrada. O retorno é `false` se a classe ainda está iniciando o Bluetooth, o número está fora da faixa ou a entrada está vazia. Consulte os campos de `out` somente quando receber `true`.

#### Exemplo

```cpp
// Send L to list entries | Envie L para ver a lista
if (Serial.read() == 'L') {
    ES_Joystick::Pairing item;
    for (uint8_t id = 1; id <= ES_Joystick::pairingCapacity(); ++id) {
        if (!ES_Joystick::pairing(id, item)) continue;
        Serial.print(item.id);
        Serial.print(item.registered ? " cadastrado" : " sem cadastro");
        Serial.println(item.blocked ? " bloqueado" : " liberado");
    }
}
```

#### Observações

Um aparelho esquecido enquanto estava bloqueado continua na lista com `registered == false` e `blocked == true`. Isso permite localizar e retirar o bloqueio mesmo sem pareamento. Para saber se a posição está conectada neste instante, consulte [`connected()`](#connected) no objeto correspondente.

**Métodos relacionados** · [`pairingId()`](#pairingid) · [`pairingCapacity()`](#pairingcapacity) · [`unblock()`](#unblock)

### `block()`

Impede que um controle opere a aplicação nesta ES32Lab. Se ele estiver conectado, a classe encerra a conexão e libera a posição para outro aparelho. O bloqueio fica salvo na placa e continua valendo depois de desligá-la. Você pode liberar o controle mais tarde sem precisar apagar o pareamento.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
bool block();
static bool block(uint8_t id);
```

#### Parâmetros

- `joystick.block()` usa o controle conectado a esse objeto.
- `ES_Joystick::block(id)` usa o número consultado na [lista](#pairing), inclusive quando o aparelho está desligado.

#### Retorno

`bool`. `true` indica que a classe aceitou o pedido. Aguarde [`pairingStatus()`](#pairingstatus) indicar `DONE` para considerar o bloqueio concluído. Se receber `false`, verifique se há um cadastro, se ele já está bloqueado ou se há outra operação em andamento.

#### Exemplo

```cpp
// Send B to block this controller | Envie B para bloquear este controle
if (Serial.read() == 'B') {
    const uint8_t id = joystick.pairingId();
    if (id && joystick.block()) {
        Serial.print("Bloqueio solicitado para o controle ");
        Serial.println(id);
    } else {
        Serial.println("Confira a conexão e o cadastro");
    }
}
```

#### Observações

A classe reconhece o controle pelo endereço Bluetooth armazenado nesta placa. Outro aparelho do mesmo modelo continua livre para se conectar. Se um dispositivo BLE mudar de endereço, ele pode aparecer como um novo controle. O bloqueio vale para aplicações que usam esse recurso da ES_Joystick.

**Métodos relacionados** · [`unblock()`](#unblock) · [`pairing()`](#pairing) · [`pairingStatus()`](#pairingstatus) · [`disconnect()`](#disconnect)

### `unblock()`

Retira o bloqueio de um controle. Após a conclusão, ligue o aparelho perto da ES32Lab e aguarde a conexão. Se o pareamento foi removido enquanto o controle estava bloqueado, siga as instruções da [primeira conexão](#como-parear-o-controle).

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
bool unblock();
static bool unblock(uint8_t id);
```

#### Parâmetros

- `joystick.unblock()` usa o último controle que o próprio objeto bloqueou por meio de `joystick.block()` nesta execução.
- `ES_Joystick::unblock(id)` usa o número da lista. Use essa forma após reiniciar a placa ou se o bloqueio foi feito por número.

#### Retorno

`bool`. `true` indica que a classe aceitou o pedido. Consulte [`pairingStatus()`](#pairingstatus) para acompanhar a operação. Se receber `false`, confira o número e o campo `blocked`.

#### Exemplo

```cpp
// Replace 2 with the ID from your list | Substitua 2 pelo ID da sua lista
if (Serial.read() == 'U') {
    const uint8_t id = 2;
    ES_Joystick::Pairing item;
    if (ES_Joystick::pairing(id, item) && item.blocked) {
        if (ES_Joystick::unblock(id)) Serial.println("Liberação solicitada");
    }
}
```

#### Observações

Chame este método mesmo sem um controle conectado. Se a entrada existia apenas para manter o bloqueio, ela sai da lista quando a liberação é concluída. Com o cadastro preservado, o campo `blocked` passa para `false`.

**Métodos relacionados** · [`block()`](#block) · [`pairing()`](#pairing) · [`pairingStatus()`](#pairingstatus)

### `forget()`

Remove da ES32Lab o cadastro e o pareamento de um único controle. Se o aparelho estiver conectado, a classe encerra a conexão. Use esse método quando quiser refazer o pareamento do início sem alterar os demais controles.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
bool forget();
static bool forget(uint8_t id);
```

#### Parâmetros

- `joystick.forget()` escolhe o controle conectado a esse objeto.
- `ES_Joystick::forget(id)` escolhe o número de um controle [cadastrado](#pairing), mesmo que esteja desligado.

#### Retorno

`bool`. `true` indica que a remoção foi solicitada. Aguarde [`pairingStatus()`](#pairingstatus) indicar `DONE`. Se o pedido for recusado, o retorno será `false`.

#### Exemplo

```cpp
// Send F only to forget the active controller | Envie F só para esquecer o controle atual
if (Serial.read() == 'F') {
    if (joystick.forget()) Serial.println("Remoção solicitada");
    else Serial.println("Confira o cadastro e tente novamente");
}
```

#### Observações

Este trecho envia o pedido assim que recebe `F`. Para conferir o número antes de confirmar, use o exemplo [Joystick-PairingManager](../../examples/Joystick/README.md#como-esquecer-apenas-um-controle). Um controle ligado e liberado pode ser encontrado novamente durante a busca. Para impedir seu retorno, use [`block()`](#block).

As configurações de calibração permanecem na placa. Para apagá-las também, use [`eraseCalibration()`](#erasecalibration) enquanto o controle ainda estiver conectado, antes de esquecer o pareamento. Um bloqueio já existente continua ativo.

**Métodos relacionados** · [`pairingId()`](#pairingid) · [`pairing()`](#pairing) · [`forgetAll()`](#forgetall) · [`pairingStatus()`](#pairingstatus)

### `forgetAll()`

Solicita a remoção dos pareamentos de todos os controles cadastrados pela ES_Joystick nesta placa, inclusive os desligados. Use quando quiser preparar a ES32Lab para um novo conjunto de controles. Para trocar apenas um aparelho, prefira [`forget()`](#forget).

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
static bool forgetAll();
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` indica que a classe aceitou o pedido para o conjunto de controles. A classe recusa o pedido se ainda está iniciando o Bluetooth, se outra operação está em andamento ou se não há cadastros para esquecer.

#### Exemplo

```cpp
// Ask for confirmation first | Peça confirmação primeiro
static bool confirm = false;
static ES_TimeInterval timer;
if (confirm && timer.intervalMillis(15000)) confirm = false;
if (Serial.available()) {
    const int key = Serial.read();
    if (key == 'T') {
        confirm = true;
        timer.resetMillis();
        Serial.println("Esquecer todos? Envie ! em até 15 segundos");
    } else if (key != '\r' && key != '\n') {
        if (confirm && key == '!') {
            if (ES_Joystick::forgetAll()) Serial.println("Remoção solicitada");
            else Serial.println("Pedido recusado");
        }
        confirm = false;
    }
}
```

#### Observações

**Desligue os controles antes de começar** para evitar que voltem a se apresentar durante a busca. Neste exemplo, envie `T` e, somente se quiser continuar, envie `!` separadamente em até 15 segundos. A confirmação pertence ao exemplo. Uma chamada direta a `ES_Joystick::forgetAll()` já solicita a operação.

A classe preserva os bloqueios, os perfis de calibração e os demais dispositivos Bluetooth da placa. Se o resultado for `ERROR`, parte dos controles pode ter sido esquecida. Consulte a lista para identificar quais cadastros ainda estão presentes.

**Métodos relacionados** · [`forget()`](#forget) · [`pairing()`](#pairing) · [`pairingStatus()`](#pairingstatus)

### `pairingStatus()`

Mostra o andamento da operação de gerenciamento mais recente aceita pela classe. O resultado é compartilhado por todas as posições da ES32Lab. Use essa consulta para saber quando pode enviar o próximo pedido sem interromper a leitura dos controles.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
static PairingStatus pairingStatus();
```

#### Parâmetros

Nenhum.

#### Retorno

Um valor de `ES_Joystick::PairingStatus`.

| Valor | Significado |
| --- | --- |
| `IDLE` | Nenhuma operação foi iniciada nesta execução. |
| `BUSY` | A placa está processando a solicitação. Continue atualizando todas as posições. |
| `DONE` | A operação foi concluída. Consulte a lista para ver o resultado. |
| `ERROR` | A operação falhou. Confira a lista antes de tentar novamente. |

#### Exemplo

```cpp
// Send B once and keep reading | Envie B uma vez e continue lendo
using Status = ES_Joystick::PairingStatus;
static bool waiting = false;
if (!waiting && Serial.read() == 'B') {
    waiting = joystick.block();
    if (!waiting) Serial.println("Pedido recusado");
}
if (waiting) {
    const auto result = ES_Joystick::pairingStatus();
    if (result == Status::DONE || result == Status::ERROR) {
        waiting = false;
        Serial.println(result == Status::DONE ? "Bloqueado" : "Falha no bloqueio");
    }
}
```

#### Observações

Acompanhe apenas pedidos que tenham retornado `true`. Um pedido recusado pode deixar visível o resultado de uma operação anterior. Evite esperar em um laço parado. A classe precisa das próximas chamadas a [`update()`](#update) ou [`updateBatch()`](#updatebatch) de J1 para avançar, inclusive depois que o controle sai. Use [`phase()`](#phase) para acompanhar a conexão em si.

**Métodos relacionados** · [`block()`](#block) · [`unblock()`](#unblock) · [`forget()`](#forget) · [`forgetAll()`](#forgetall) · [`update()`](#update)

[Voltar ao índice](#índice)

---

## Estado de entrada e constantes

### `input()`

Reúne os comandos da leitura atual em uma estrutura. Na mesma consulta você pode observar o direcional, os botões, as duas alavancas e os gatilhos disponíveis. Se houver um perfil de calibração ativo, esses dados já incluem os ajustes.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
const InputState& input() const;
```

#### Parâmetros

Nenhum.

#### Retorno

Referência de leitura a `ES_Joystick::InputState` com os campos abaixo. Os ajustes ativos já foram aplicados.

#### Exemplo

```cpp
// Read the right stick and trigger on a PS4 | Leia a alavanca direita e o gatilho R2 no PS4
const auto& estado = joystick.input();
Serial.println(estado.rx);
Serial.println(estado.r2);
```

#### Observações

Leia os campos antes de atualizar novamente. Uma referência acompanha o estado do objeto. Para comparar dois instantes, guarde uma cópia com `auto anterior = joystick.input();` antes da próxima leitura. Um campo zerado também pode representar uma entrada ausente.

**Métodos relacionados** · [`rawAxes()`](#rawaxes) · [`capability()`](#capability) · [`pressed()`](#pressed) · [`direction()`](#direction)

| Atributos de `InputState` | Tipo | Como usar |
| --- | --- | --- |
| `model`, `mode`, `confirmed` | `Model`, `Mode`, `bool` | Perfil, modo da chave e confirmação. |
| `directions` | `uint8_t` | Conjunto das setas ativas, inclusive diagonais. |
| `buttons` | `uint16_t` | Conjunto dos botões pressionados ao mesmo tempo. |
| `x`, `y` | `int16_t` | Analógico esquerdo de −512 a 511. Centro em 0. Direita e baixo são positivos. |
| `rx`, `ry` | `int16_t` | Analógico direito na mesma escala. |
| `l2`, `r2` | `uint8_t` | Curso dos gatilhos de 0, solto, a 255, totalmente pressionado. |

Campos sem entrada correspondente podem ficar em zero. Use [`capability()`](#capability) para saber o que já foi identificado. O método auxiliar de comparação está disponível para MOCUTE-032, TCQI e PS4. Para comparar dois estados, guarde `auto anterior = joystick.input();` antes de atualizar e use `joystick.input().differs(anterior)` depois. O método `bool InputState::differs(const InputState& other) const` devolve `true` se algum campo da tabela mudou.

### Mapa de botões

Use o prefixo `ES_Joystick::` antes de cada constante. Por exemplo, `ES_Joystick::BUTTON1` e `ES_Joystick::BUTTON_BOTTOM` representam a mesma ação. Os valores são máscaras que permitem guardar vários comandos em um só campo.

| `Button` | Valor | PS4 | MOCUTE-032 | TCQI |
| --- | ---: | --- | --- | --- |
| `BUTTON1` ou `BUTTON_BOTTOM` | 1 | X | X | Centro ou botão avulso |
| `BUTTON2` ou `BUTTON_RIGHT` | 2 | Círculo | A | — |
| `BUTTON3` ou `BUTTON_LEFT` | 4 | Quadrado | iOS | — |
| `BUTTON4` ou `BUTTON_TOP` | 8 | Triângulo | Triângulo | — |
| `START` | 16 | OPTIONS | START curto | — |
| `L1`, `R1` | 32, 64 | Botões superiores | — | — |
| `L2`, `R2` | 128, 256 | Gatilhos como botões | — | — |
| `SHARE` | 512 | SHARE | — | — |
| `L3`, `R3` | 1024, 2048 | Clique de cada analógico | — | — |
| `PS_BUTTON` | 4096 | Botão PS | — | — |
| `TOUCHPAD` | 8192 | Clique do painel tátil | — | — |

O mapa mostra os valores de fábrica. É possível trocar as quatro ações principais com [`setCalibration()`](#setcalibration). As quatro constantes de `Direction` são `UP` (1), `DOWN` (2), `LEFT` (4) e `RIGHT` (8). Use o tipo correto ao consultar os comandos. Por exemplo, a seta `RIGHT` e o botão `BUTTON_RIGHT` têm funções diferentes.

[Voltar ao índice](#índice)

---

## Direções e analógicos

No PS4, o direcional digital tem prioridade sobre o analógico esquerdo na leitura das setas. Na ausência de uma seta digital, uma inclinação suficiente ativa a direção correspondente. Duas setas podem formar uma diagonal. Para medir a intensidade da inclinação, use os eixos. No TCQI e no MOCUTE em KEY, cada eixo representa apenas os extremos e o centro (−512, 0 ou 511).

### `x()`

Lê o deslocamento horizontal da alavanca esquerda, já corrigido pela calibração em uso. O sinal informa o sentido e a distância até zero indica quanto a alavanca foi inclinada. Uma aplicação pode usar essa medida para regular a velocidade de um movimento horizontal.

**Compatibilidade** · PS4 e MOCUTE-032 em GAME com leitura proporcional. MOCUTE-032 em KEY e TCQI com leitura digital.

#### Sintaxe

```cpp
int x() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`int` de −512 à esquerda até 511 à direita, com zero no centro.

#### Exemplo

```cpp
// Read the horizontal displacement | Leia o deslocamento horizontal
int horizontal = joystick.x();
```

#### Observações

No PS4, use `input().rx` para consultar a alavanca direita. Se precisar reagir à seta física mesmo com a alavanca em repouso, use `left()` e `right()`.

**Métodos relacionados** · [`y()`](#y) · [`left()`](#left) · [`right()`](#right) · [`rawAxes()`](#rawaxes)

### `y()`

Lê o deslocamento vertical da alavanca esquerda. O sentido segue o de uma tela com origem no alto. Ao empurrar a alavanca para cima o número diminui, e ao puxá-la para baixo ele aumenta.

**Compatibilidade** · PS4 e MOCUTE-032 em GAME com leitura proporcional. MOCUTE-032 em KEY e TCQI com leitura digital.

#### Sintaxe

```cpp
int y() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`int` de −512 para cima até 511 para baixo, com zero no centro.

#### Exemplo

```cpp
// Read the vertical displacement | Leia o deslocamento vertical
int vertical = joystick.y();
```

#### Observações

Se a sua aplicação considera positivo o sentido para cima, inverta o sinal em uma variável do tipo `int`. No PS4, `input().ry` representa a outra alavanca.

**Métodos relacionados** · [`x()`](#x) · [`up()`](#up) · [`down()`](#down) · [`input()`](#input)

### `direction()`

Verifica uma direção pelo nome que a aplicação fornecer. Isso permite usar a mesma rotina para consultar setas diferentes, por exemplo ao percorrer uma lista de comandos configurados pelo usuário.

**Compatibilidade** · PS4 e MOCUTE-032 em GAME ou KEY. No TCQI, cada toque gera um pulso curto.

#### Sintaxe

```cpp
bool direction(Direction d) const;
```

#### Parâmetros

`d` (`Direction`) indica qual seta consultar. Escolha `ES_Joystick::UP`, `DOWN`, `LEFT` ou `RIGHT`, sempre com o prefixo `ES_Joystick::`.

#### Retorno

`bool`. `true` se a seta indicada estiver ativa, inclusive em diagonal.

#### Exemplo

```cpp
// Check one of the four directions | Consulte uma das quatro direções
if (joystick.direction(ES_Joystick::UP)) Serial.println("Cima");
```

#### Observações

Em uma diagonal, duas consultas podem retornar `true` na mesma leitura. Ao precisar de um único passo por ação, passe a mesma constante para `justPressed()`.

**Métodos relacionados** · [`up()`](#up) · [`down()`](#down) · [`left()`](#left) · [`right()`](#right) · [`justPressed()`](#justpressed)

### `up()`

Informa se a direção para cima está ativa. É o atalho de `direction(ES_Joystick::UP)`. Use a consulta para manter o deslocamento de uma seleção para cima enquanto o controle transmitir esse estado.

**Compatibilidade** · PS4 e MOCUTE-032 em GAME ou KEY. No TCQI, cada toque gera um pulso curto.

#### Sintaxe

```cpp
bool up() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` enquanto essa direção estiver ativa no estado atual.

#### Exemplo

```cpp
// Read the upward command | Leia o comando para cima
if (joystick.up()) Serial.println("cima");
```

#### Observações

Para voltar apenas um item por toque em um menu, use `justPressed(ES_Joystick::UP)`. Uma diagonal para cima também ativa esta leitura.

**Métodos relacionados** · [`down()`](#down) · [`direction()`](#direction) · [`y()`](#y) · [`justPressed()`](#justpressed)

### `down()`

Indica se o controle aponta para baixo. Equivale a `direction(ES_Joystick::DOWN)`. A aplicação pode usar esse estado para deslocar uma janela de leitura até que a direção seja solta.

**Compatibilidade** · PS4 e MOCUTE-032 em GAME ou KEY. No TCQI, cada toque gera um pulso curto.

#### Sintaxe

```cpp
bool down() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` enquanto essa direção estiver ativa no estado atual.

#### Exemplo

```cpp
// Read the downward command | Leia o comando para baixo
if (joystick.down()) Serial.println("baixo");
```

#### Observações

Quando precisar dosar a velocidade, consulte `y()` em um controle analógico. Esta função só distingue a direção ativa da inativa.

**Métodos relacionados** · [`up()`](#up) · [`direction()`](#direction) · [`y()`](#y) · [`justReleased()`](#justreleased)

### `left()`

Consulta a direção para a esquerda. Equivale a `direction(ES_Joystick::LEFT)`. Pode ser usada para recuar uma seleção ou diminuir um ajuste enquanto o comando permanecer ativo.

**Compatibilidade** · PS4 e MOCUTE-032 em GAME ou KEY. No TCQI, cada toque gera um pulso curto.

#### Sintaxe

```cpp
bool left() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` enquanto essa direção estiver ativa no estado atual.

#### Exemplo

```cpp
// Read the left command | Leia o comando para a esquerda
if (joystick.left()) Serial.println("esquerda");
```

#### Observações

Se o objetivo for detectar uma diagonal, consulte também `up()` ou `down()` antes da próxima atualização. Para recuar apenas uma posição, use `justPressed(ES_Joystick::LEFT)`.

**Métodos relacionados** · [`right()`](#right) · [`direction()`](#direction) · [`x()`](#x) · [`justPressed()`](#justpressed)

### `right()`

Consulta a direção para a direita. Equivale a `direction(ES_Joystick::RIGHT)`. Use-a para avançar um cursor ou indicar em um painel o sentido escolhido pelo operador.

**Compatibilidade** · PS4 e MOCUTE-032 em GAME ou KEY. No TCQI, cada toque gera um pulso curto.

#### Sintaxe

```cpp
bool right() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` enquanto essa direção estiver ativa no estado atual.

#### Exemplo

```cpp
// Read the right command | Leia o comando para a direita
if (joystick.right()) Serial.println("direita");
```

#### Observações

Uma alavanca e uma seta podem indicar a mesma direção. Para saber a intensidade da inclinação, leia `x()`. No TCQI, use um acionamento por passo.

**Métodos relacionados** · [`left()`](#left) · [`direction()`](#direction) · [`x()`](#x) · [`justPressed()`](#justpressed)

Veja [Joystick-Axes](../../examples/Joystick/README.md#joystick-axes) para acompanhar os quatro eixos e os dois gatilhos no Monitor Serial.

[Voltar ao índice](#índice)

---

## Botões e eventos

Para manter uma ação enquanto o botão estiver apertado, consulte `pressed()`. Para confirmar uma opção uma única vez no início do toque, consulte `justPressed()`. Leia os eventos **antes da próxima atualização**. A desconexão limpa os comandos sem criar eventos artificiais de soltura.

O **TCQI** transmite pulsos curtos de pressionar e soltar, inclusive nas setas. Manter o dedo no botão não mantém o comando ativo. Use [`justPressed()`](#justpressed) para mover um passo por toque e [`updateBatch()`](#updatebatch) para acompanhar pulsos rápidos.

### `pressed()`

Lê o estado atual do botão solicitado. Se o controle informa que o botão continua apertado, o resultado permanece verdadeiro nas consultas seguintes. É útil para ações que devem durar enquanto o operador mantém a pressão.

**Compatibilidade** · MOCUTE-032 e PS4 conforme o [mapa de botões](#mapa-de-botões). No TCQI, o único botão lógico é B1. Para as setas, use `direction()`.

#### Sintaxe

```cpp
bool pressed(Button button) const;
```

#### Parâmetros

`button` (`Button`) é uma constante do [mapa de botões](#mapa-de-botões). Escolha, por exemplo, `ES_Joystick::BUTTON1` para a ação comum ou `ES_Joystick::L3` para o clique da alavanca esquerda do PS4.

#### Retorno

`bool`. `true` quando o botão aparece pressionado no estado atual.

#### Exemplo

```cpp
// Check the left stick click on the PS4 | Confira o clique da alavanca esquerda no PS4
if (joystick.pressed(ES_Joystick::L3)) Serial.println("L3");
```

#### Observações

O argumento deve ser um botão disponível no perfil. Por exemplo, `L3` significa o clique da alavanca esquerda no PS4. Para observar dois botões juntos, faça as duas consultas na mesma atualização.

**Métodos relacionados** · [`button1()`](#button1) · [`justPressed()`](#justpressed) · [`justReleased()`](#justreleased) · [`input()`](#input)

### `button1()`

Consulta a ação principal B1. Equivale a `pressed(ES_Joystick::BUTTON1)`. É uma boa escolha para confirmar uma seleção em uma aplicação que precisa funcionar com qualquer um dos três perfis. O botão indicado abaixo corresponde ao mapa de fábrica.

**Compatibilidade** · MOCUTE-032 e PS4 com X. No TCQI, centro do anel e botão avulso enviam o mesmo pulso de B1.

#### Sintaxe

```cpp
bool button1() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` quando o comando está ativo.

#### Exemplo

```cpp
// Check the main action | Consulte a ação principal
if (joystick.button1()) Serial.println("BUTTON1");
```

#### Observações

O TCQI transforma os dois botões redondos no mesmo comando. Não é possível saber qual deles originou o toque. Para contar confirmações, use `justPressed(ES_Joystick::BUTTON1)`.

**Métodos relacionados** · [`pressed()`](#pressed) · [`justPressed()`](#justpressed) · [`button2()`](#button2)

### `button2()`

Consulta a ação B2, equivalente a `pressed(ES_Joystick::BUTTON2)`. Pode ser usada para cancelar uma seleção ou retornar à tela anterior. O botão físico correspondente depende do perfil e do mapeamento salvo. O botão indicado abaixo corresponde ao mapa de fábrica.

**Compatibilidade** · MOCUTE-032 com A e PS4 com círculo. No TCQI esta consulta permanece falsa.

#### Sintaxe

```cpp
bool button2() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` quando o comando está ativo.

#### Exemplo

```cpp
// Check the secondary action | Consulte a segunda ação
if (joystick.button2()) Serial.println("BUTTON2");
```

#### Observações

Se o projeto também precisar do TCQI, ofereça outra forma de cancelar, como uma opção do próprio menu selecionável com B1.

**Métodos relacionados** · [`button1()`](#button1) · [`pressed()`](#pressed) · [`setCalibration()`](#setcalibration)

### `button3()`

Consulta B3, equivalente a `pressed(ES_Joystick::BUTTON3)`. Use esse comando para uma ação auxiliar, como alternar a unidade de medida mostrada no display. O botão indicado abaixo corresponde ao mapa de fábrica.

**Compatibilidade** · MOCUTE-032 com iOS e PS4 com quadrado. No TCQI esta consulta permanece falsa.

#### Sintaxe

```cpp
bool button3() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` quando o comando está ativo.

#### Exemplo

```cpp
// Check the third action | Consulte a terceira ação
if (joystick.button3()) Serial.println("BUTTON3");
```

#### Observações

B3 representa a terceira ação do perfil. Ao trocar as ações no menu de calibração, a mesma chamada acompanha o novo mapeamento.

**Métodos relacionados** · [`button4()`](#button4) · [`pressed()`](#pressed) · [`calibration()`](#calibration)

### `button4()`

Consulta B4, equivalente a `pressed(ES_Joystick::BUTTON4)`. Por exemplo, a aplicação pode mostrar detalhes de uma leitura enquanto esse comando estiver ativo. O botão indicado abaixo corresponde ao mapa de fábrica.

**Compatibilidade** · MOCUTE-032 e PS4 com triângulo. No TCQI esta consulta permanece falsa.

#### Sintaxe

```cpp
bool button4() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` quando o comando está ativo.

#### Exemplo

```cpp
// Check the fourth action | Consulte a quarta ação
if (joystick.button4()) Serial.println("BUTTON4");
```

#### Observações

Se a tela precisar permanecer aberta depois que o usuário soltar o botão, altere uma variável da aplicação quando `justPressed(ES_Joystick::BUTTON4)` ocorrer.

**Métodos relacionados** · [`button3()`](#button3) · [`justPressed()`](#justpressed) · [`setCalibration()`](#setcalibration)

### `start()`

Lê o botão de função identificado pela constante `START`. É o atalho de `pressed(ES_Joystick::START)`. A aplicação pode aproveitar um toque curto para abrir o menu de configuração.

**Compatibilidade** · MOCUTE-032 com START e PS4 com OPTIONS. No TCQI esta consulta permanece falsa.

#### Sintaxe

```cpp
bool start() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` quando o comando está ativo.

#### Exemplo

```cpp
// Read the settings button | Leia o botão de configuração
if (joystick.start()) Serial.println("START");
```

#### Observações

No MOCUTE, a pressão prolongada em START também controla a alimentação. No PS4, o botão central PS é um comando separado, consultado com `pressed(ES_Joystick::PS_BUTTON)`.

**Métodos relacionados** · [`pressed()`](#pressed) · [`justPressed()`](#justpressed) · [`model()`](#model)

### `justPressed()`

Compara o estado atual com o anterior e detecta o início de uma pressão. Uma aplicação pode avançar uma opção do menu por toque, mesmo que o usuário mantenha o comando pressionado por vários ciclos.

**Compatibilidade** · MOCUTE-032, TCQI e PS4, conforme o [mapa de comandos](#mapa-de-botões). O TCQI oferece quatro setas e apenas B1.

#### Sintaxe

```cpp
bool justPressed(Button b) const;
bool justPressed(Direction d) const;
```

#### Parâmetros

Passe apenas um argumento. Use `b` (`Button`) para um botão, como `ES_Joystick::BUTTON1`, ou `d` (`Direction`) para uma seta, como `ES_Joystick::RIGHT`.

#### Retorno

`bool`. `true` apenas na atualização em que o comando começou.

#### Exemplo

```cpp
// Confirm or move to the next option once | Confirme ou avance apenas uma opção por toque
if (joystick.justPressed(ES_Joystick::BUTTON1)) Serial.println("Confirmar");
if (joystick.justPressed(ES_Joystick::RIGHT)) Serial.println("Próxima opção");
```

#### Observações

A consulta não consome o evento. Duas chamadas na mesma atualização veem o mesmo resultado. Conte a ação em um único local e, ao usar a leitura em lote, faça isso na função que recebe cada relatório.

**Métodos relacionados** · [`justReleased()`](#justreleased) · [`pressed()`](#pressed) · [`direction()`](#direction) · [`updateBatch()`](#updatebatch)

### `justReleased()`

Detecta quando um botão ou uma direção passou de ativo para inativo. Isso permite concluir um ajuste no momento em que o usuário solta o comando e distinguir esse momento dos demais ciclos de repouso.

**Compatibilidade** · MOCUTE-032, TCQI e PS4, conforme o [mapa de comandos](#mapa-de-botões). O TCQI oferece quatro setas e apenas B1.

#### Sintaxe

```cpp
bool justReleased(Button b) const;
bool justReleased(Direction d) const;
```

#### Parâmetros

Passe apenas um argumento. Use `b` (`Button`) para um botão, como `ES_Joystick::BUTTON1`, ou `d` (`Direction`) para uma seta, como `ES_Joystick::UP`.

#### Retorno

`bool`. `true` apenas na atualização em que o comando terminou.

#### Exemplo

```cpp
// Handle the end of a command | Trate o fim do comando
if (joystick.justReleased(ES_Joystick::BUTTON1)) Serial.println("Soltou B1");
if (joystick.justReleased(ES_Joystick::UP)) Serial.println("Soltou a seta");
```

#### Observações

No TCQI, a soltura é enviada pelo próprio controle logo após o toque. Ela não mede quanto tempo o dedo permaneceu no botão. Trate a perda de conexão separadamente, pois ela limpa a entrada sem criar solturas.

**Métodos relacionados** · [`justPressed()`](#justpressed) · [`connected()`](#connected) · [`updateBatch()`](#updatebatch)

Para detectar uma combinação, consulte os dois comandos na mesma atualização.

```cpp
// Confirm while holding right | Confirme enquanto mantém a direita ativa
if (joystick.right() && joystick.justPressed(ES_Joystick::BUTTON1)) {
    Serial.println("Confirmar ajuste à direita");
}
```

[Voltar ao índice](#índice)

---

## Calibração dos analógicos e botões

Se o cursor se deslocar com a alavanca solta, confira o centro do eixo. Se dois botões estão em posições diferentes das esperadas, troque suas ações. Comece pelo [Joystick-Calibration](../../examples/Joystick/README.md#joystick-calibration). Os ajustes valem para o PS4 e o MOCUTE-032. Coloque o MOCUTE em **GAME** para medir o analógico. O TCQI só envia comandos digitais.

### `rawAxes()`

Mostra as posições recebidas antes de aplicar os limites, o centro e a zona morta. Compare o valor em repouso com o valor alcançado na borda para descobrir se uma alavanca precisa de ajuste.

**Compatibilidade** · PS4 com quatro eixos e MOCUTE-032 em GAME com dois. No TCQI e no MOCUTE-032 em KEY, `count` fica em zero.

#### Sintaxe

```cpp
const RawAxes& rawAxes() const;
```

#### Parâmetros

Nenhum.

#### Retorno

Referência de leitura a `ES_Joystick::RawAxes`. Os campos `x`, `y`, `rx`, `ry`, `count` e `hat` são `uint8_t`.

#### Exemplo

```cpp
// Print raw X only if the stick is available | Mostre o X bruto apenas quando houver alavanca
if (joystick.rawAxes().count >= 2) Serial.println(joystick.rawAxes().x);
```

#### Observações

Confira primeiro o campo `count`. Um valor central de 128 em um eixo ausente é apenas o valor inicial da estrutura. Para uma aplicação que usa as leituras corrigidas, prefira `input()`.

**Métodos relacionados** · [`input()`](#input) · [`calibration()`](#calibration) · [`setDeadZone()`](#setdeadzone)

| Campo de `RawAxes` | Interpretação |
| --- | --- |
| `count` | Quantidade de eixos disponíveis. Zero para digital, 2 para um analógico e 4 para dois. |
| `x`, `y`, `rx`, `ry` | Valores de 0 a 255. O valor central padrão é 128. Confira `count` antes de usar. |
| `hat` | Código do direcional, de 0 a 7 para as oito orientações. Um valor maior indica que nenhuma orientação está ativa. |

### `calibration()`

Fornece o perfil que a classe está usando agora, com os limites de cada eixo e os destinos dos quatro botões principais. O perfil pode ter vindo da placa ou ter sido ajustado durante a conexão atual.

**Compatibilidade** · PS4 e MOCUTE-032. Ambos aceitam perfis. No TCQI a consulta devolve os valores iniciais, sem ajustes por controle.

#### Sintaxe

```cpp
const Calibration& calibration() const;
```

#### Parâmetros

Nenhum.

#### Retorno

Referência de leitura a `ES_Joystick::Calibration`. Cada eixo tem limites próprios. O campo `face` guarda o mapeamento dos botões.

#### Exemplo

```cpp
// Read the current horizontal center | Consulte o centro horizontal em uso
auto perfil = joystick.calibration();
Serial.println(perfil.x.center);
```

#### Observações

Use `auto perfil = joystick.calibration();` para obter uma cópia editável. A alteração dessa cópia só passa a valer depois que a classe aceitar o perfil em `setCalibration()`.

**Métodos relacionados** · [`setCalibration()`](#setcalibration) · [`calibrationLoaded()`](#calibrationloaded) · [`rawAxes()`](#rawaxes)

### Campos do perfil

| Campo | Tipo | Valor inicial e finalidade |
| --- | --- | --- |
| `x`, `y`, `rx`, `ry` | `AxisCalibration` | Ajuste da alavanca esquerda e da direita, separado por eixo. |
| `minimum`, `center`, `maximum` | `uint8_t` | Dentro de cada eixo, começam em 0, 128 e 255. |
| `deadZone` | `uint8_t` | Começa em 8. Com centro em 128, os valores de 120 a 135 ficam em zero. Com raio 0, apenas o centro fica em zero. |
| `face[4]` | `uint8_t` por posição | Inicia em `{1, 2, 3, 4}`. Cada posição de 0 a 3 guarda a ação de destino de um botão físico, de B1 a B4. |

Os métodos auxiliares da tabela abaixo atuam sobre o perfil de **PS4 e MOCUTE-032**. O ajuste de eixos do MOCUTE vale em GAME, e a troca de botões também vale em KEY. Os exemplos usam a cópia `perfil` criada acima.

| Método | O que faz e o que devolve | Exemplo |
| --- | --- | --- |
| `bool AxisCalibration::valid() const` | Confere se há pelo menos 16 passos úteis de cada lado da zona morta. | `perfil.x.valid()` |
| `int16_t AxisCalibration::normalize(uint8_t value) const` | Converte a leitura bruta de 0 a 255 em −512 a 511. Se o ajuste for inválido, devolve 0. | `perfil.x.normalize(128)` |
| `bool Calibration::valid() const` | Verifica os quatro eixos e se cada destino de 1 a 4 aparece uma vez. | `perfil.valid()` |
| `bool Calibration::swapButtons(uint8_t first, uint8_t second)` | Troca os destinos de duas posições físicas de 1 a 4. Devolve `false` se algum número estiver fora da faixa. Use números de posição, como 3 para B3. | `perfil.swapButtons(1, 2)` |
| `void Calibration::apply(InputState& state, const RawAxes& raw) const` | Ajusta uma cópia do estado original para PS4 ou MOCUTE, usando os eixos brutos. Sem retorno. A classe já faz isso ao fornecer `input()`. Repetir a aplicação pode inverter o mapeamento novamente. | `perfil.apply(estadoOriginal, eixos)` |

### `setCalibration()`

Aplica um conjunto de ajustes à conexão atual. A classe verifica os limites de cada eixo e o mapa dos quatro botões e, se forem válidos, recalcula a entrada com o novo perfil.

**Compatibilidade** · PS4 e MOCUTE-032. O MOCUTE permite remapear botões em GAME e KEY. A correção dos eixos vale apenas em GAME. O TCQI não usa perfil de calibração.

#### Sintaxe

```cpp
bool setCalibration(const Calibration& value);
```

#### Parâmetros

`value` é uma referência de leitura a um perfil `Calibration`. Ele deve conter limites válidos para os quatro eixos e usar cada destino de 1 a 4 uma única vez em `face`. Consulte os [campos do perfil](#campos-do-perfil).

#### Retorno

`bool`. `true` quando o perfil foi aplicado. Se os valores forem inválidos ou a sessão não aceitar ajustes, retorna `false` e conserva o perfil anterior.

#### Exemplo

```cpp
// Swap B1 and B2 once for this session | Troque B1 e B2 uma vez nesta conexão
if (joystick.justPressed(ES_Joystick::START)) {
    auto ajuste = joystick.calibration();
    if (ajuste.swapButtons(1, 2)) joystick.setCalibration(ajuste);
}
```

#### Observações

Leia os eventos de pressão e soltura antes de aplicar o perfil. O ajuste sincroniza o estado anterior para evitar eventos causados pela troca. Aplique a troca de botões uma única vez, pois repeti-la desfaz a alteração.

**Métodos relacionados** · [`calibration()`](#calibration) · [`saveCalibration()`](#savecalibration) · [`resetCalibration()`](#resetcalibration)

### `setDeadZone()`

Define a região, em torno do centro, na qual a classe considera que a alavanca está parada. Ajuste-a se o valor oscilar sem ninguém tocar no controle. O mesmo raio vale para todos os eixos analógicos disponíveis naquele momento.

**Compatibilidade** · PS4 e MOCUTE-032 em GAME. O TCQI e o MOCUTE-032 em KEY não têm eixos analógicos disponíveis.

#### Sintaxe

```cpp
bool setDeadZone(uint8_t radius);
```

#### Parâmetros

`radius` (`uint8_t`) é o raio em passos brutos do eixo. O valor inicial é 8. A classe aceita apenas ajustes que preservem ao menos 16 passos úteis de cada lado da região central.

#### Retorno

`bool`. `true` quando o novo raio foi aplicado. Retorna `false` sem eixos analógicos disponíveis ou se o ajuste deixar pouco curso útil.

#### Exemplo

```cpp
// Try a radius of twelve raw steps | Experimente um raio de doze passos brutos
if (joystick.setDeadZone(12)) Serial.println("Zona morta ajustada");
```

#### Observações

Comece com o menor raio que estabiliza a leitura. Um raio grande reduz a resposta a movimentos leves. Se precisar de raios diferentes para X e Y, edite esses campos numa cópia do perfil e use `setCalibration()`.

**Métodos relacionados** · [`rawAxes()`](#rawaxes) · [`setCalibration()`](#setcalibration) · [`saveCalibration()`](#savecalibration)

### `resetCalibration()`

Retoma o centro, os limites, a zona morta e a ordem original de B1 a B4 para a conexão atual. É útil para comparar o comportamento do controle antes e depois de um ajuste.

**Compatibilidade** · PS4 e MOCUTE-032. O MOCUTE permite remapear botões em GAME e KEY. A correção dos eixos vale apenas em GAME. O TCQI não usa perfil de calibração.

#### Sintaxe

```cpp
void resetCalibration();
```

#### Parâmetros

Nenhum.

#### Retorno

`void`. Sem valor de retorno.

#### Exemplo

```cpp
// Use defaults for this session | Use os padrões nesta conexão
joystick.resetCalibration();
```

#### Observações

O perfil salvo na placa permanece disponível para a próxima conexão. Se você salvar depois de restaurar, os valores padrão substituirão os que estavam gravados.

**Métodos relacionados** · [`eraseCalibration()`](#erasecalibration) · [`calibrationLoaded()`](#calibrationloaded) · [`saveCalibration()`](#savecalibration)

### `saveCalibration()`

Grava o perfil ativo na memória interna da ES32Lab, associado à identidade do controle conectado. Na próxima conexão à mesma placa, a classe procura esse perfil e o aplica automaticamente, mesmo que o controle ocupe outra posição.

**Compatibilidade** · PS4 e MOCUTE-032. O MOCUTE permite remapear botões em GAME e KEY. A correção dos eixos vale apenas em GAME. O TCQI não usa perfil de calibração.

#### Sintaxe

```cpp
bool saveCalibration();
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` se o perfil foi gravado. `false` se faltar um controle identificado que aceite a operação ou se houver falha na gravação.

#### Exemplo

```cpp
// Save on a single confirmation | Grave após uma única confirmação
if (joystick.justPressed(ES_Joystick::START) && joystick.saveCalibration()) Serial.println("Perfil salvo");
```

#### Observações

Acione a gravação após uma confirmação do usuário, uma vez por ajuste. O perfil contém os eixos e o mapa de botões. As cores da posição e as avaliações das saídas têm tratamento separado.

**Métodos relacionados** · [`setCalibration()`](#setcalibration) · [`calibrationLoaded()`](#calibrationloaded) · [`eraseCalibration()`](#erasecalibration)

### `eraseCalibration()`

Remove da memória da ES32Lab o perfil do controle conectado. Quando a operação é aceita, a leitura volta aos valores de fábrica e a próxima conexão também usa esses padrões, até que um novo perfil seja salvo.

**Compatibilidade** · PS4 e MOCUTE-032. O MOCUTE permite remapear botões em GAME e KEY. A correção dos eixos vale apenas em GAME. O TCQI não usa perfil de calibração.

#### Sintaxe

```cpp
bool eraseCalibration();
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` se o perfil foi removido ou já estava ausente e a operação foi concluída. `false` se não houver controle compatível conectado ou se ocorrer erro de acesso à memória.

#### Exemplo

```cpp
// Run only after the user confirms deletion | Execute apenas após o usuário confirmar a exclusão
if (joystick.pressed(ES_Joystick::BUTTON2) && joystick.justPressed(ES_Joystick::START)) {
    if (joystick.eraseCalibration()) Serial.println("Perfil removido");
}
```

#### Observações

Reserve essa ação para uma confirmação explícita no menu de ajustes. Os outros perfis e os vínculos Bluetooth são preservados. Para apenas comparar as leituras, use `resetCalibration()`. No exemplo, a confirmação é manter B2 pressionado e dar um toque em START.

**Métodos relacionados** · [`resetCalibration()`](#resetcalibration) · [`saveCalibration()`](#savecalibration) · [`deviceId()`](#deviceid)

### `calibrationLoaded()`

Informa se o perfil ativo foi carregado da memória da placa ou gravado com sucesso nesta conexão. É útil para exibir “Perfil salvo” depois de reconhecer o controle.

**Compatibilidade** · PS4 e MOCUTE-032. O MOCUTE permite remapear botões em GAME e KEY. A correção dos eixos vale apenas em GAME. O TCQI não usa perfil de calibração.

#### Sintaxe

```cpp
bool calibrationLoaded() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` se o perfil ativo corresponde ao que foi recuperado ou salvo. `false` para os padrões iniciais, ajustes temporários ou perfil indisponível.

#### Exemplo

```cpp
// Show whether the active profile was saved | Indique se o perfil ativo foi salvo
if (joystick.calibrationLoaded()) Serial.println("Usando perfil salvo");
```

#### Observações

Ao editar o perfil ou restaurar os padrões temporariamente, a indicação volta a `false`. Nesse caso ainda pode haver um perfil anterior guardado na placa.

**Métodos relacionados** · [`calibration()`](#calibration) · [`saveCalibration()`](#savecalibration) · [`resetCalibration()`](#resetcalibration)

### Coleta de centro e alcance

**Compatibilidade** · Os cinco métodos de coleta usam os eixos do PS4 ou do MOCUTE-032 em GAME. A coleta exige movimento proporcional e não se aplica ao TCQI ou ao modo KEY.

Declare `ES_Joystick::CalibrationSampler coleta;` fora de `loop()`. Use uma etapa por vez, como no [exemplo de calibração](../../examples/Joystick/Joystick-Calibration/Joystick-Calibration.ino). Reinicie a coleta quando trocar de controle.

| Etapa | Método de `CalibrationSampler` | Como usar |
| --- | --- | --- |
| 1 | `void reset()` | `coleta.reset();` descarta as amostras. Sem retorno. |
| 2 | `bool addCenter(const RawAxes& raw)` | Com as alavancas soltas, chame `coleta.addCenter(joystick.rawAxes())`. Aceita 2 ou 4 eixos, entre 96 e 160, com variação máxima de 16 passos. Se o centro oscilar demais, reinicie. |
| 3 | `bool hasCenter() const` | `coleta.hasCenter()` indica se há ao menos uma amostra de centro válida. |
| 4 | `bool addRange(const RawAxes& raw)` | Gire as alavancas pela borda. Chame `coleta.addRange(joystick.rawAxes())` para cada leitura. Retorna `true` se aceitou o alcance. A quantidade de eixos deve ser a mesma. |
| 5 | `bool finish(Calibration& output) const` | `coleta.finish(perfil)` atualiza o perfil se cada lado alcançou pelo menos 48 passos além do centro e os ajustes são válidos. Preserva o mapa de botões. Se retornar `false`, o perfil recebido fica intacto. |

```cpp
// After measuring the full range | Depois de medir todo o curso
auto perfilFinal = joystick.calibration();
if (coleta.finish(perfilFinal) && joystick.setCalibration(perfilFinal)) {
    Serial.println("Confira os movimentos antes de salvar");
}
```

[Voltar ao índice](#índice)

---

## Recursos disponíveis no controle

A classe mantém uma indicação por recurso na sessão atual. Em controles genéricos compatíveis com PS4, teste cada função que o seu projeto exige. Mesmo que o controle se conecte, o alcance dos gatilhos e a resposta da barra, dos motores, dos sensores ou do áudio podem variar. Consulte a [tabela de recursos do PS4](docs/README.md#recursos-e-métodos-do-ps4) para encontrar a leitura ou a ação correspondente.

| `ES_Joystick::Feature` | Como conferir |
| --- | --- |
| `LEFT_STICK`, `RIGHT_STICK` | A classe verifica quantos eixos o perfil oferece. Confira o movimento em [`rawAxes()`](#rawaxes). |
| `ANALOG_L2`, `ANALOG_R2` | Solte totalmente e pressione devagar. A classe procura uma subida entre níveis intermediários na mesma pressão. Confira [`input().l2` e `input().r2`](#input). |
| `RGB`, `VIBRATION`, `SPEAKER` | Observe a luz, sinta a vibração ou ouça o bipe. Use a [tela de saídas](../../examples/Joystick/Joystick-Diagnostics/README.md#saídas) para registrar o resultado. |

### `capability()`

Consulta o que a classe sabe sobre uma função específica do controle. Use o resultado para escolher quais ajustes oferecer ao usuário ou indicar quando uma função precisa ser conferida.

**Compatibilidade** · MOCUTE-032, TCQI e PS4. A resposta considera o perfil e o modo ativo do controle.

#### Sintaxe

```cpp
Capability capability(Feature feature) const;
```

#### Parâmetros

`feature` (`ES_Joystick::Feature`) identifica o recurso da [tabela de recursos](#recursos-disponíveis-no-controle), como `LEFT_STICK` para a alavanca esquerda ou `ANALOG_L2` para o curso de L2.

#### Retorno

`ES_Joystick::Capability`. `UNKNOWN` indica falta de informação, `CONFIRMED` indica confirmação e `UNAVAILABLE` indica indisponibilidade.

#### Exemplo

```cpp
// Check whether L2 showed intermediate levels | Confira se L2 apresentou níveis intermediários
auto l2 = joystick.capability(ES_Joystick::Feature::ANALOG_L2);
if (l2 == ES_Joystick::Capability::CONFIRMED) Serial.println("L2 analógico");
```

#### Observações

Para confirmar o curso de um gatilho, solte-o e pressione devagar. A classe procura dois níveis intermediários em subida, separados por pelo menos 16 unidades na mesma pressão. A confirmação indica variação, sem medir a precisão mecânica.

**Métodos relacionados** · [`setCapability()`](#setcapability) · [`rawAxes()`](#rawaxes) · [`input()`](#input)

### `setCapability()`

Permite registrar, durante a conexão atual, a conclusão do usuário sobre uma função do PS4. Por exemplo, a aplicação pode perguntar se a barra acendeu e guardar a resposta para decidir se deve usá-la como indicador.

**Compatibilidade** · PS4. O recurso não se aplica ao MOCUTE-032 nem ao TCQI.

#### Sintaxe

```cpp
bool setCapability(Feature feature, Capability state);
```

#### Parâmetros

- `feature` (`Feature`) aceita `ANALOG_L2`, `ANALOG_R2`, `RGB`, `VIBRATION` ou `SPEAKER`.
- `state` (`Capability`) registra `UNKNOWN` para pendente, `CONFIRMED` para confirmado ou `UNAVAILABLE` para indisponível.

#### Retorno

`bool`. `true` se a avaliação foi registrada. `false` para um perfil, recurso ou valor incompatível. Os eixos das alavancas são identificados automaticamente.

#### Exemplo

```cpp
// Record a visual confirmation with the up arrow | Registre a confirmação visual com a seta para cima
if (joystick.justPressed(ES_Joystick::UP)) {
    joystick.setCapability(ES_Joystick::Feature::RGB, ES_Joystick::Capability::CONFIRMED);
}
```

#### Observações

O registro não ativa nem desativa o componente físico. A classe limpa essas informações ao trocar de conexão. Use `UNKNOWN` para deixar a função em avaliação novamente.

**Métodos relacionados** · [`capability()`](#capability) · [`setRGB()`](#setrgb) · [`vibrate()`](#vibrate) · [`tone()`](#tone)

[Voltar ao índice](#índice)

---

## Cores e barra de luz

A cor da **vaga** pode aparecer na tela para qualquer modelo. O envio de cor para a **barra de luz** depende de um PS4 compatível. A configuração inicial de J1 a J4 é amarelo, azul, verde e violeta. Veja [Joystick-PlayerColor](../../examples/Joystick/README.md#joystick-playercolor) e [Joystick-PS4Outputs](../../examples/Joystick/README.md#joystick-ps4outputs).

### `playerColor()`

Consulta ou define a cor de identificação de uma posição. A aplicação pode usar essa cor no display mesmo quando o controle não tem luz própria. Se o envio automático estiver ativo, a classe também solicita a nova cor à barra do PS4.

**Compatibilidade** · MOCUTE-032, TCQI e PS4 para a cor no display. A barra física requer um PS4 com RGB.

#### Sintaxe

```cpp
Color playerColor() const;
void playerColor(uint8_t r, uint8_t g, uint8_t b);
```

#### Parâmetros

Para consultar a cor, chame sem argumentos. Para alterá-la, informe `r` (vermelho), `g` (verde) e `b` (azul). Cada canal é `uint8_t` de 0 a 255, com zero para apagado e 255 para intensidade máxima.

#### Retorno

`ES_Joystick::Color` ao consultar ou `void` ao alterar.

#### Exemplo

```cpp
// Choose a color and read it back | Escolha a cor e consulte o valor definido
joystick.playerColor(0, 120, 255);
auto cor = joystick.playerColor();
```

#### Observações

O valor pertence ao objeto. Ele é conservado quando um controle sai e outro ocupa a mesma posição. Uma cor manual enviada com `setRGB()` não altera o resultado desta consulta.

**Métodos relacionados** · [`resetPlayerColor()`](#resetplayercolor) · [`autoRGB()`](#autorgb) · [`setRGB()`](#setrgb)

As três funções de cor abaixo servem para os três modelos, inclusive em um display sem barra de luz no controle. O tipo `ES_Joystick::Color` guarda `r`, `g` e `b` como `uint8_t`. Veja como converter a cor para uma tela de 16 bits.

| Método de `Color` | Utilidade | Exemplo |
| --- | --- | --- |
| `static Color defaultFor(uint8_t player)` | Devolve a cor original de J1 a J4. Para uma vaga inválida, devolve preto. | `auto padrao = ES_Joystick::Color::defaultFor(1);` |
| `uint16_t rgb565() const` | Sem parâmetros. Converte a cor para RGB de 16 bits. | `uint16_t tinta = cor.rgb565();` |
| `uint16_t bgr565() const` | Sem parâmetros. Inverte vermelho e azul na conversão para telas que usam BGR. | `uint16_t tinta = cor.bgr565();` |

### `resetPlayerColor()`

Descarta a cor personalizada do objeto e recupera a cor padrão da posição. Use ao encerrar uma personalização, por exemplo quando o usuário volta ao menu principal.

**Compatibilidade** · MOCUTE-032, TCQI e PS4 para a cor no display. A barra física requer um PS4 com RGB.

#### Sintaxe

```cpp
void resetPlayerColor();
```

#### Parâmetros

Nenhum.

#### Retorno

`void`. Sem valor de retorno.

#### Exemplo

```cpp
// Restore the default channel color | Restaure a cor padrão da posição
joystick.resetPlayerColor();
```

#### Observações

Se o envio automático estiver desativado, a cor lógica muda e a barra pode continuar mostrando a cor manual. Reative `autoRGB(true)` para solicitar a identificação da posição no PS4.

**Métodos relacionados** · [`playerColor()`](#playercolor) · [`autoRGB()`](#autorgb) · [`setRGB()`](#setrgb)

### `autoRGB()`

Controla o envio automático da cor de identificação à barra do PS4. Ao ativá-lo, a classe solicita a cor da posição e volta a aplicá-la em novas conexões. Sem argumento, informa se essa opção está habilitada.

**Compatibilidade** · A configuração pertence à posição e pode ser feita antes da conexão. O envio da cor é exclusivo de controles PS4 com barra RGB.

#### Sintaxe

```cpp
bool autoRGB() const;
void autoRGB(bool enabled);
```

#### Parâmetros

Sem parâmetros, consulta a configuração. Com `enabled` (`bool`), use `true` para ativar ou `false` para desativar. A opção começa ligada quando a biblioteca inclui o suporte a RGB do PS4.

#### Retorno

`bool` ao consultar ou `void` ao alterar.

#### Exemplo

```cpp
// Restore automatic identification | Restaure a identificação automática
joystick.autoRGB(true);
if (joystick.autoRGB()) Serial.println("Cor automática");
```

#### Observações

Desativar o envio automático cancela atualizações pendentes de cor. A barra pode conservar a última cor recebida. O valor consultado descreve a configuração da classe e não confirma a resposta da barra.

**Métodos relacionados** · [`playerColor()`](#playercolor) · [`setRGB()`](#setrgb) · [`resetPlayerColor()`](#resetplayercolor)

### `setRGB()`

Solicita uma cor para a barra do PS4 conectado. É útil para sinalizar o estado da aplicação, como uma confirmação ou um aviso temporário. A cor associada à posição continua disponível em `playerColor()`.

**Compatibilidade** · PS4 com barra RGB controlável por Bluetooth. O MOCUTE-032 e o TCQI não recebem esse comando.

#### Sintaxe

```cpp
bool setRGB(uint8_t r, uint8_t g, uint8_t b, uint8_t format = 0);
```

#### Parâmetros

- `r`, `g` e `b` (`uint8_t`) são as intensidades de vermelho, verde e azul, de 0 a 255.
- `format` (`uint8_t`, opcional) começa em 0. Os formatos 1, 2 e 3 são alternativas de comunicação para controles que não respondem ao padrão.

#### Retorno

`bool`. `true` quando a biblioteca aceita o pedido. `false` se o formato for inválido ou a saída não estiver disponível na sessão.

#### Exemplo

```cpp
// Show a red indicator when B1 is pressed | Mostre um indicador vermelho ao pressionar B1
if (joystick.justPressed(ES_Joystick::BUTTON1)) joystick.setRGB(255, 0, 0);
```

#### Observações

Faça o pedido quando houver mudança de estado e mantenha as leituras em andamento. Para voltar à identificação normal, chame `autoRGB(true)`. Comece com o formato padrão e confirme visualmente o resultado.

**Métodos relacionados** · [`autoRGB()`](#autorgb) · [`playerColor()`](#playercolor) · [`setCapability()`](#setcapability)

[Voltar ao índice](#índice)

---

## Vibração

Com o PS4 conectado, é possível ativar cada motor separadamente. A intensidade informada é um pedido. Confira a resposta física em [Joystick-Diagnostics](../../examples/Joystick/Joystick-Diagnostics/README.md#saídas).

### `vibrate()`

Aciona um ou os dois motores durante um intervalo definido, sem interromper o processamento dos comandos. Intensidades diferentes permitem distinguir sinais, como a confirmação de um ajuste e o aviso de que se chegou ao limite.

**Compatibilidade** · PS4 com motores de vibração compatíveis. Recurso ausente no MOCUTE-032 e no TCQI.

#### Sintaxe

```cpp
bool vibrate(uint8_t left, uint8_t right, uint16_t durationMs = 300);
```

#### Parâmetros

- `left` e `right` (`uint8_t`) são as intensidades dos motores esquerdo e direito, de 0 a 255. Use zero no lado que deve ficar parado.
- `durationMs` (`uint16_t`, opcional) indica o tempo em milissegundos. O padrão é 300 e o máximo efetivo é 2000. Tempo zero ou as duas intensidades em zero pedem a parada.

#### Retorno

`bool`. `true` quando o pedido é aceito. `false` se a saída não estiver disponível ou não for possível agendar o pulso.

#### Exemplo

```cpp
// Pulse the left motor for 250 ms | Acione o motor esquerdo por 250 ms
if (joystick.justPressed(ES_Joystick::L1)) joystick.vibrate(160, 0, 250);
```

#### Observações

Uma nova chamada substitui o pulso anterior e reinicia o tempo. Use `justPressed()` para gerar um pulso por toque. Valores de duração acima de dois segundos são limitados a dois segundos.

**Métodos relacionados** · [`stopVibration()`](#stopvibration) · [`leftMotor()`](#leftmotor) · [`rightMotor()`](#rightmotor)

### `stopVibration()`

Solicita a parada dos dois motores, mesmo que ainda reste tempo de vibração. Use quando o usuário cancelar uma ação ou sair de uma tela de teste.

**Compatibilidade** · PS4 com motores de vibração compatíveis. Recurso ausente no MOCUTE-032 e no TCQI.

#### Sintaxe

```cpp
bool stopVibration();
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` se o pedido foi aceito na conexão atual. `false` se a saída de vibração não estiver disponível.

#### Exemplo

```cpp
// Cancel the pulse with B2 | Interrompa o pulso com B2
if (joystick.justPressed(ES_Joystick::BUTTON2)) joystick.stopVibration();
```

#### Observações

Equivale a `vibrate(0, 0, 0)`. A parada dos motores preserva a cor da barra e o comando de som em curso. Para interromper também o bipe, faça o pedido de áudio separadamente.

**Métodos relacionados** · [`vibrate()`](#vibrate) · [`noTone()`](#notone) · [`leftMotor()`](#leftmotor) · [`rightMotor()`](#rightmotor)

### `leftMotor()`

Lê a intensidade que a classe mantém para o motor esquerdo. Pode alimentar uma barra no display e indicar quando termina um pulso solicitado pela aplicação.

**Compatibilidade** · PS4 com motores de vibração compatíveis. Recurso ausente no MOCUTE-032 e no TCQI.

#### Sintaxe

```cpp
uint8_t leftMotor() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`uint8_t` de 0 a 255. Zero indica motor parado ou recurso indisponível.

#### Exemplo

```cpp
// Read the requested left intensity | Leia a intensidade solicitada à esquerda
Serial.println(joystick.leftMotor());
```

#### Observações

O controle não fornece uma medição da rotação. Se o número mudar na tela e não houver vibração, verifique o motor separadamente com o diagnóstico do PS4.

**Métodos relacionados** · [`vibrate()`](#vibrate) · [`rightMotor()`](#rightmotor) · [`stopVibration()`](#stopvibration)

### `rightMotor()`

Lê a intensidade solicitada para o motor direito. Compare com o motor esquerdo para visualizar qual lado a aplicação acionou e se ambos receberam a mesma intensidade.

**Compatibilidade** · PS4 com motores de vibração compatíveis. Recurso ausente no MOCUTE-032 e no TCQI.

#### Sintaxe

```cpp
uint8_t rightMotor() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`uint8_t` de 0 a 255. Zero indica motor parado ou recurso indisponível.

#### Exemplo

```cpp
// Read the requested right intensity | Leia a intensidade solicitada à direita
Serial.println(joystick.rightMotor());
```

#### Observações

O valor volta a zero ao fim do pulso ou após um pedido de parada. Uma leitura positiva confirma o valor configurado na classe, sem garantir que o motor tenha girado.

**Métodos relacionados** · [`vibrate()`](#vibrate) · [`leftMotor()`](#leftmotor) · [`stopVibration()`](#stopvibration)

[Voltar ao índice](#índice)

---

## Som no alto-falante

Use bipes curtos para confirmar uma ação. Comece com o fone desconectado. A reprodução depende do alto-falante do controle e pode sofrer interrupções quando o rádio está ocupado. A interface pública desta edição oferece tons no alto-falante. Reprodução de arquivos WAV ou MP3 e seleção da saída para fones ficam fora desta interface.

### `tone()`

Pede ao alto-falante do PS4 um sinal sonoro de frequência e duração definidas. A aplicação continua a receber comandos durante a reprodução. Um novo pedido substitui o anterior e o som antigo não é retomado.

**Compatibilidade** · PS4 com alto-falante acessível por Bluetooth. O MOCUTE-032 e o TCQI não oferecem essa saída.

#### Sintaxe

```cpp
bool tone(uint16_t frequencyHz, uint16_t durationMs);
```

#### Parâmetros

- `frequencyHz` (`uint16_t`) define a frequência de 100 a 4000 Hz. Quanto maior a frequência, mais agudo o som.
- `durationMs` (`uint16_t`) define a duração de 1 a 2000 milissegundos. Por exemplo, 200 corresponde a um quinto de segundo.

#### Retorno

`bool`. `true` se o pedido foi aceito localmente. Valores fora da faixa, microfone ativo ou saída indisponível podem causar `false`.

#### Exemplo

```cpp
// Play a short confirmation beep | Emita um bipe curto de confirmação
if (joystick.justPressed(ES_Joystick::BUTTON1)) joystick.tone(1000, 200);
```

#### Observações

Use um toque para iniciar cada aviso. Frequências ou tempos fora da faixa são recusados. Aguarde o fim do teste do microfone e confira o som no próprio controle, de preferência com o fone desconectado.

**Métodos relacionados** · [`noTone()`](#notone) · [`toneActive()`](#toneactive) · [`startMicrophoneTest()`](#startmicrophonetest)

### `noTone()`

Solicita o encerramento do bipe desta conexão antes do prazo previsto. Pode ser usado para silenciar um aviso quando o operador confirmar a mensagem ou mudar de tela.

**Compatibilidade** · PS4 com alto-falante acessível por Bluetooth. O MOCUTE-032 e o TCQI não oferecem essa saída.

#### Sintaxe

```cpp
bool noTone();
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` se a saída aceita o comando de parada, inclusive se já estiver em silêncio.

#### Exemplo

```cpp
// Silence the alert with B2 | Silencie o aviso com B2
if (joystick.justPressed(ES_Joystick::BUTTON2)) joystick.noTone();
```

#### Observações

O comando atua somente no áudio desta posição. Se a aplicação também acionou os motores, use `stopVibration()` para interrompê-los. Um pedido aceito não significa que havia um som tocando.

**Métodos relacionados** · [`tone()`](#tone) · [`toneActive()`](#toneactive) · [`stopVibration()`](#stopvibration)

### `toneActive()`

Informa se a classe mantém um pedido de tom ativo para esta conexão. Permite indicar a reprodução na tela ou evitar que um segundo aviso substitua o primeiro.

**Compatibilidade** · PS4 com alto-falante acessível por Bluetooth. O MOCUTE-032 e o TCQI não oferecem essa saída.

#### Sintaxe

```cpp
bool toneActive() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` enquanto o tom está ativo na classe. `false` se não houver reprodução em curso ou se o recurso não estiver disponível.

#### Exemplo

```cpp
// Check the local audio status | Consulte o estado local do áudio
if (joystick.toneActive()) Serial.println("Bipe em andamento");
```

#### Observações

A indicação acompanha o processamento do tom na ES32Lab. A biblioteca não consegue ouvir o alto-falante. Aguarde a saída de áudio terminar de fechar antes de iniciar o teste do microfone.

**Métodos relacionados** · [`tone()`](#tone) · [`noTone()`](#notone) · [`startMicrophoneTest()`](#startmicrophonetest)

No [Joystick-PS4Tone](../../examples/Joystick/README.md#joystick-ps4tone) os botões escolhem o som. No [diagnóstico, tela 4](../../examples/Joystick/Joystick-Diagnostics/README.md#saídas), pressione **triângulo** para ouvir o bipe.

[Voltar ao índice](#índice)

---

## Bateria do PS4

O [Joystick-Diagnostics](../../examples/Joystick/Joystick-Diagnostics/README.md#bateria-do-ps4) mostra a bateria no alto das sete telas do PS4. Envie `?` pelo Monitor Serial para consultar também o estado do cabo e da recarga. Para saber quanto resta de carga, use [`batteryLevel()`](#batterylevel). Para consultar também a recarga, use [`battery()`](#battery).

**Configuração** · As duas consultas estão disponíveis por padrão com o perfil PS4. A opção `ES_JOY_BATTERY` acompanha `ES_JOY_PS4` em [Config.h](core/Config.h). Se você desativar a leitura com `ES_JOY_BATTERY=0` em toda a compilação, o diagnóstico funciona sem o indicador, e os dois métodos deixam de estar disponíveis.

### `batteryLevel()`

Informa a porcentagem estimada de carga. Você pode usá-la para desenhar um indicador ou avisar o operador quando for hora de recarregar o controle.

**Compatibilidade** · PS4 com relatório Bluetooth completo. O MOCUTE-032 e o TCQI não fornecem esta leitura.

#### Sintaxe

```cpp
int batteryLevel() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`int`. O valor **−1** indica que a carga está indisponível. Guarde o resultado em uma variável com sinal, como `int`. O PS4 envia faixas de carga. A classe usa o meio de cada faixa, de 5% a 95% em passos de 10 pontos percentuais, e 100% no limite superior. Por exemplo, 65% representa a faixa de 60% a 69%. Ao ligar o controle, conectar o cabo ou retirá-lo, a estimativa pode oscilar. Aguarde alguns segundos antes de comparar as leituras.

#### Exemplo

Com `joystick.begin()` já chamado no `setup()`, use este trecho no `loop()`. O aviso aparece apenas quando o valor muda.

```cpp
joystick.update();
static int previous = -2;
const int level = joystick.batteryLevel();
if (level != previous) {
    previous = level;
    if (level < 0) Serial.println("Sem leitura"); // Unavailable | Sem leitura
    else Serial.printf("Bateria: %d%%\n", level);
}
```

#### Observações

Consulte a bateria depois de [`update()`](#update) ou [`updateBatch()`](#updatebatch). Uma mudança apenas na bateria não gera um evento de botão nem faz `update()` retornar `true`. Por isso, faça a consulta fora de `if (joystick.update())`. Ao desconectar, trocar de controle ou receber um relatório básico, a leitura volta a `-1`. Nesse caso, mostre `--` no lugar da porcentagem. Um pacote rejeitado não altera o estado da bateria. Se apenas os botões responderem, consulte [`requestExtendedReport()`](#requestextendedreport).

**Métodos relacionados** · [`battery()`](#battery) · [`connected()`](#connected)

### `battery()`

Reúne a estimativa de carga e o estado da alimentação do controle. Use esta consulta quando precisar distinguir o cabo conectado, a recarga em andamento e o fim da recarga.

**Compatibilidade** · PS4 com relatório Bluetooth completo. O MOCUTE-032 e o TCQI não informam esses dados.

#### Sintaxe

```cpp
Battery battery() const;
```

#### Parâmetros

Nenhum.

#### Retorno

Uma cópia de `ES_Joystick::Battery` com os dados da última leitura processada.

| Consulta ou campo | Significado |
| --- | --- |
| `available()` | Retorna `true` quando há uma estimativa válida de carga. |
| `percent` (`int8_t`) | A mesma porcentagem de [`batteryLevel()`](#batterylevel), ou −1 sem estimativa. |
| `cableConnected` | O controle informou que detectou o cabo. |
| `charging` | O controle informou que está carregando. Pode aparecer mesmo em 100%. |
| `full` | O controle confirmou o fim da recarga com o cabo conectado. |

#### Exemplo

Após atualizar o controle, consulte os campos juntos. Execute este trecho ao solicitar o estado no Monitor Serial.

```cpp
const auto b = joystick.battery();
if (b.available()) Serial.printf("Bateria: %d%%\n", int(b.percent));
else Serial.println("Sem leitura");

// Check the reported state | Confira o estado informado pelo controle
if (b.full) Serial.println("Carga completa");
else if (b.charging) Serial.println("Carregando");
else if (b.cableConnected) Serial.println("Cabo conectado, recarga sem confirmação");
```

#### Observações

Para saber se a recarga terminou, consulte `b.full`. Com `b.percent == 100` e `b.charging == true`, o controle ainda informa que está carregando. Quando ele confirma o fim da recarga, `b.full` passa a `true` e `b.charging` a `false`.

Cada controle tem sua própria leitura. Alguns modelos compatíveis enviam um valor fixo ou omitem o estado da recarga. Se o relatório aceito trouxer um código de bateria reservado ou de erro, a classe mantém a indicação de cabo quando disponível e deixa a porcentagem em −1. Um valor fixo válido não permite avaliar a saúde ou a autonomia da bateria.

**Métodos relacionados** · [`batteryLevel()`](#batterylevel) · [`requestExtendedReport()`](#requestextendedreport)

---

## Touchpad e sensores de movimento

Para o **clique** do painel tátil, use `joystick.pressed(ES_Joystick::TOUCHPAD)`. Para localizar os **dedos**, deslize-os pela superfície sem precisar clicar. Para observar uma **inclinação ou um giro**, use [`motion()`](#motion).

### `touch()`

Lê a posição atual de até dois dedos na superfície do PS4. Permite deslocar um cursor, selecionar uma região ou comparar a distância entre dois contatos. O clique mecânico do painel é informado separadamente pelo botão `TOUCHPAD`.

**Compatibilidade** · PS4 que envia coordenadas de toque no relatório completo. MOCUTE-032 e TCQI não oferecem essa leitura.

#### Sintaxe

```cpp
const Touchpad& touch() const;
```

#### Parâmetros

Nenhum.

#### Retorno

Referência de leitura a `ES_Joystick::Touchpad`. Cada posição fornece um `ES_Joystick::TouchPoint`.

#### Exemplo

```cpp
// Count fingers touching the pad | Conte os dedos em contato com a superfície
const auto& painel = joystick.touch();
Serial.println(painel.count());
```

#### Observações

Percorra as posições 0 e 1 e verifique `active` em cada uma. Se o primeiro dedo sair, a posição 1 pode continuar ativa sozinha. O número de contatos informa quantos dedos existem, sem indicar em quais posições estão.

**Métodos relacionados** · [`pressed()`](#pressed) · [`requestExtendedReport()`](#requestextendedreport) · [`updateBatch()`](#updatebatch)

```cpp
// Inspect both slots, even with one finger | Confira as duas posições mesmo com um dedo
for (unsigned i = 0; i < 2; ++i) {
    const auto& dedo = joystick.touch().point(i);
    if (!dedo.active) continue;
    Serial.print(dedo.id);
    Serial.print("  X = ");
    Serial.print(dedo.x);
    Serial.print("  Y = ");
    Serial.println(dedo.y);
}
```

| Método de `Touchpad` | Retorno e uso |
| --- | --- |
| `unsigned count() const` | Quantidade de dedos ativos, de 0 a 2. Use `joystick.touch().count()`. |
| `const TouchPoint& point(unsigned i) const` | Contato na posição 0 ou 1. Uma posição inválida devolve um contato inativo. Veja `painel.point(1)`. |
| `uint32_t samples() const` | Número de amostras de toque processadas, mesmo sem mudança. Consulte `painel.samples()`. |
| `uint32_t invalid() const` | Quantidade de relatórios com uma contagem de amostras acima do limite. Consulte `painel.invalid()`. |
| `uint32_t clamped() const` | Contatos cujas coordenadas precisaram ser limitadas à área válida. Consulte `painel.clamped()`. |

Em `TouchPoint`, `active` é um `bool` que indica contato, `id` é o identificador `uint8_t` do dedo naquele toque, e `x` e `y` são `uint16_t`. A origem fica no canto superior esquerdo. X vai de 0 a 1919 e Y de 0 a 941. Para desenhar dois pontos, escolha a cor pela posição 0 ou 1 e apague cada ponto quando `active` ficar falso. Veja a [tela 3](../../examples/Joystick/Joystick-Diagnostics/README.md#touchpad-e-clique).

### `motion()`

Reúne as leituras mais recentes do acelerômetro e do giroscópio. O primeiro percebe aceleração e a influência da gravidade. O segundo responde à velocidade com que você gira o controle. Use os três eixos para observar mudanças de inclinação ou detectar movimentos.

**Compatibilidade** · PS4 com dados de movimento no relatório completo. MOCUTE-032 e TCQI não oferecem essa leitura.

#### Sintaxe

```cpp
const Motion& motion() const;
```

#### Parâmetros

Nenhum.

#### Retorno

Referência de leitura a `ES_Joystick::Motion`. Os vetores `int16_t accel[3]` e `int16_t gyro[3]` guardam X, Y e Z nas posições 0, 1 e 2. Os dados são brutos, sem conversão para g, ângulos ou graus por segundo.

#### Exemplo

```cpp
// Read the Z rotation after the first sample | Leia o giro no eixo Z após a primeira amostra
const auto& m = joystick.motion();
if (m.available()) Serial.println(m.gyro[2]);
```

#### Observações

Consulte os sensores após cada atualização, mesmo quando `update()` devolver `false`. Antes de interpretar os números, observe o controle em repouso e em movimento. Para obter um ângulo, a aplicação precisaria tratar e calibrar os valores brutos.

**Métodos relacionados** · [`requestExtendedReport()`](#requestextendedreport) · [`update()`](#update) · [`touch()`](#touch)

- `bool Motion::available() const` indica se já chegou alguma amostra de movimento. Confira `m.available()` antes de ler os valores.
- `uint32_t Motion::samples() const` conta as amostras recebidas, inclusive com os valores repetidos. Guarde `m.samples()` para identificar uma nova leitura.

Essas duas consultas não recebem parâmetros. Com o controle apoiado, anote os valores. Depois incline e gire o controle e observe se mudam. Um relatório pode conter os campos mesmo quando o sensor não responde. Veja a [tela 6](../../examples/Joystick/Joystick-Diagnostics/README.md#acelerômetro-e-giroscópio).

### `requestExtendedReport()`

Solicita ao PS4 a leitura de informações adicionais. Em alguns controles, esse pedido faz o aparelho passar a enviar o relatório completo com as coordenadas dos dedos, os sensores, a [bateria](#bateria-do-ps4) e a indicação do conector de áudio.

**Compatibilidade** · PS4. O recurso não se aplica ao MOCUTE-032 nem ao TCQI.

#### Sintaxe

```cpp
bool requestExtendedReport();
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `false` se não houver um PS4 conectado. `true` indica que a classe aceitou a solicitação. A mudança do formato dos relatórios depende do controle.

#### Exemplo

```cpp
// Use SHARE to request more data | Use SHARE para solicitar os dados adicionais
if (joystick.justPressed(ES_Joystick::SHARE)) joystick.requestExtendedReport();
```

#### Observações

Se a conexão estiver pronta e só os botões responderem, faça um pedido e continue lendo. Confira se `motion().available()` passa a ser verdadeiro ou se `touch().samples()` aumenta. Evite enviar o pedido a cada ciclo.

**Métodos relacionados** · [`motion()`](#motion) · [`touch()`](#touch) · [`microphone()`](#microphone)

### Leitura direta de relatórios

Os quatro métodos auxiliares a seguir tratam dados do **PS4**. No uso normal, [`update()`](#update) já faz a leitura. Os métodos abaixo atuam em objetos independentes, como `ES_Joystick::Motion sensor;` e `ES_Joystick::Touchpad painelLocal;`. As referências fornecidas por `motion()` e `touch()` são apenas para consulta.

| Método | Uso em um objeto independente |
| --- | --- |
| `void Touchpad::reset()` | `painelLocal.reset();` limpa contatos e contadores, sem parâmetros nem retorno. |
| `bool Touchpad::update(const uint8_t* report, size_t len)` | `painelLocal.update(dados, tamanho)` indica se os contatos mudaram. |
| `void Motion::reset()` | `sensor.reset();` limpa eixos e contagem, sem parâmetros nem retorno. |
| `bool Motion::decode(const uint8_t* report, size_t length)` | `sensor.decode(dados, tamanho)` indica se recebeu uma amostra de movimento. |

Em ambos os leitores, `dados` aponta para o identificador do relatório, depois do prefixo Bluetooth `0xA1`, e `tamanho` é o número de bytes. O relatório completo `0x11` tem 78 bytes. O simples `0x01`, de 10 bytes, limpa as leituras desses recursos.

[Voltar ao índice](#índice)

---

## Microfone do headset

Conecte um **fone com microfone ao PS4** e espere a detecção do plugue. A classe mede a atividade do microfone do acessório durante 15 segundos. A medição fornece nível e pico relativos e não grava voz. Veja o [passo a passo na tela 7](../../examples/Joystick/Joystick-Diagnostics/README.md#microfone-do-headset).

### `startMicrophoneTest()`

Abre uma janela de até 15 segundos para observar a intensidade da voz no microfone de um headset conectado ao PS4. A cada novo teste, o medidor zera o pico e os contadores de áudio anteriores.

**Compatibilidade** · PS4 que reconhece um headset com microfone e envia os dados de voz por Bluetooth. Indisponível no MOCUTE-032 e no TCQI.

#### Sintaxe

```cpp
bool startMicrophoneTest();
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` se a janela de medição foi aberta. `false` se o headset ainda não foi reconhecido, o áudio estiver em uso, o teste já estiver ativo ou o recurso estiver indisponível.

#### Exemplo

```cpp
// Start measuring with B1 | Comece a medir com B1
if (joystick.justPressed(ES_Joystick::BUTTON1)) joystick.startMicrophoneTest();
```

#### Observações

Espere os campos `headphones` e `plugged` ficarem verdadeiros e o bipe anterior terminar. Continue chamando a leitura durante o teste para atualizar o nível e controlar o prazo. Faça silêncio, fale e faça outra pausa.

**Métodos relacionados** · [`microphone()`](#microphone) · [`stopMicrophoneTest()`](#stopmicrophonetest) · [`toneActive()`](#toneactive)

### `microphone()`

Informa se o conector detectou o headset, se a medição está ativa e se já chegaram dados do microfone. Use o nível recente para desenhar uma barra e o pico para mostrar a maior atividade observada desde o início do teste.

**Compatibilidade** · PS4 que reconhece um headset com microfone e envia os dados de voz por Bluetooth. Indisponível no MOCUTE-032 e no TCQI.

#### Sintaxe

```cpp
MicrophoneStatus microphone() const;
```

#### Parâmetros

Nenhum.

#### Retorno

Uma cópia de `ES_Joystick::MicrophoneStatus` com os atributos abaixo.

#### Exemplo

```cpp
// Read the level once audio frames are available | Leia o nível após a chegada dos primeiros quadros de áudio
auto mic = joystick.microphone();
if (mic.active && mic.frames > 0) Serial.println(mic.level);
```

#### Observações

Verifique `frames` antes de interpretar um nível zero. Sem quadros válidos, ainda não é possível diferenciar silêncio de falta de dados. O medidor não fornece o áudio para gravação nem mede decibéis.

**Métodos relacionados** · [`startMicrophoneTest()`](#startmicrophonetest) · [`stopMicrophoneTest()`](#stopmicrophonetest) · [`requestExtendedReport()`](#requestextendedreport)

| Campo | Tipo | Significado |
| --- | --- | --- |
| `headphones`, `plugged` | `bool` | O primeiro indica a presença dos fones, o segundo a do microfone. Para iniciar, os dois devem ser verdadeiros. |
| `active` | `bool` | A janela de medição está em andamento. |
| `level`, `peak` | `uint8_t` | Nível recente e maior nível do teste, de 0 a 100 em escala relativa, sem unidade de decibéis. |
| `frames` | `uint32_t` | Quadros válidos recebidos. Se for zero, ainda faltam dados para interpretar o silêncio. |
| `invalid` | `uint32_t` | Pacotes de microfone sem quadros utilizáveis. |

### `stopMicrophoneTest()`

Encerra antes do prazo a medição do microfone, por exemplo quando o usuário sai do diagnóstico. O nível instantâneo volta a zero. O pico e os contadores podem ser consultados enquanto a conexão permanecer ativa, até o próximo teste.

**Compatibilidade** · PS4 que reconhece um headset com microfone e envia os dados de voz por Bluetooth. Indisponível no MOCUTE-032 e no TCQI.

#### Sintaxe

```cpp
bool stopMicrophoneTest();
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` ao aceitar a parada de um teste ativo. `false` quando não há teste em curso ou a conexão deixou de estar disponível.

#### Exemplo

```cpp
// End the measurement with B2 | Encerre a medição com B2
if (joystick.justPressed(ES_Joystick::BUTTON2)) joystick.stopMicrophoneTest();
```

#### Observações

A remoção do headset e o limite de tempo também encerram o teste durante as atualizações. Se o teste já terminou, uma nova chamada de parada pode retornar `false`.

**Métodos relacionados** · [`microphone()`](#microphone) · [`startMicrophoneTest()`](#startmicrophonetest) · [`tone()`](#tone)

[Voltar ao índice](#índice)

---

## Busca de controles e Wi-Fi

Os controles compartilham o rádio da ES32Lab. As funções desta seção são **estáticas** e valem para todas as posições. Você pode definir o modo antes de `begin()`. Continue atualizando cada objeto durante as pausas. Veja [Joystick-WiFiCoexistence](../../examples/Joystick/README.md#joystick-wificoexistence).

### `pauseDiscovery()`

Pede à placa que interrompa as buscas por novos controles. Pode ser útil durante uma operação que usa Wi-Fi com frequência. Os controles já conectados continuam enviando comandos.

**Compatibilidade** · MOCUTE-032, TCQI e PS4. A configuração do rádio é compartilhada por todas as posições.

#### Sintaxe

```cpp
static void pauseDiscovery();
```

#### Parâmetros

Nenhum.

#### Retorno

`void`. Sem valor de retorno.

#### Exemplo

```cpp
// Pause new searches during data transfer | Pause a busca durante a transferência de dados
ES_Joystick::pauseDiscovery();
```

#### Observações

O rádio pode concluir uma conexão já iniciada. Controles conhecidos de Bluetooth clássico também podem solicitar reconexão durante a pausa. Para voltar a localizar um TCQI desligado, retome a busca.

**Métodos relacionados** · [`resumeDiscovery()`](#resumediscovery) · [`discoveryPaused()`](#discoverypaused) · [`discoveryActive()`](#discoveryactive)

### `resumeDiscovery()`

Retira a pausa e permite que a ES32Lab volte a procurar dispositivos. Use ao entrar na tela de conexão ou quando precisar substituir um controle sem reiniciar o restante da aplicação.

**Compatibilidade** · MOCUTE-032, TCQI e PS4. A configuração do rádio é compartilhada por todas as posições.

#### Sintaxe

```cpp
static void resumeDiscovery();
```

#### Parâmetros

Nenhum.

#### Retorno

`void`. Sem valor de retorno.

#### Exemplo

```cpp
// Allow the next controller to connect | Libere a busca pelo próximo controle
ES_Joystick::resumeDiscovery();
```

#### Observações

A busca começa quando existe posição livre e o rádio está disponível. Continue atualizando J1, mesmo vazio. Se todas as posições estiverem ocupadas, libere uma antes de aguardar outro controle.

**Métodos relacionados** · [`pauseDiscovery()`](#pausediscovery) · [`discoveryActive()`](#discoveryactive) · [`disconnect()`](#disconnect)

### `discoveryPaused()`

Informa se a aplicação pediu a suspensão das buscas. Use para mostrar ao operador se o botão de um menu deve oferecer a opção de pausar ou a de retomar a procura.

**Compatibilidade** · MOCUTE-032, TCQI e PS4. A configuração do rádio é compartilhada por todas as posições.

#### Sintaxe

```cpp
static bool discoveryPaused();
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` enquanto o pedido de pausa estiver em vigor.

#### Exemplo

```cpp
// Read the requested search state | Consulte o estado de busca solicitado
if (ES_Joystick::discoveryPaused()) Serial.println("Busca em pausa");
```

#### Observações

A informação representa a escolha da aplicação. Logo depois de pedir a pausa, uma varredura ainda pode estar terminando. Consulte também `discoveryActive()` para saber o que o rádio faz naquele instante.

**Métodos relacionados** · [`pauseDiscovery()`](#pausediscovery) · [`resumeDiscovery()`](#resumediscovery) · [`discoveryActive()`](#discoveryactive)

### `discoveryActive()`

Verifica se há uma varredura Bluetooth clássico ou BLE em curso. Pode orientar um indicador de atividade no painel sem confundir busca por novos dispositivos com a comunicação dos que já estão conectados.

**Compatibilidade** · MOCUTE-032, TCQI e PS4. A configuração do rádio é compartilhada por todas as posições.

#### Sintaxe

```cpp
static bool discoveryActive();
```

#### Parâmetros

Nenhum.

#### Retorno

`bool`. `true` durante a busca ativa. `false` quando o rádio não está procurando dispositivos, inclusive nos intervalos entre buscas.

#### Exemplo

```cpp
// Check for an active scan | Verifique se há uma busca em andamento
if (ES_Joystick::discoveryActive()) Serial.println("Buscando");
```

#### Observações

Uma leitura falsa é normal nos intervalos entre buscas e quando todas as posições estão ocupadas. Para saber se existe uma pausa solicitada pelo programa, consulte `discoveryPaused()`.

**Métodos relacionados** · [`discoveryPaused()`](#discoverypaused) · [`phase()`](#phase) · [`connected()`](#connected)

### `setDiscoveryMode()`

Escolhe a intensidade da procura por controles. O modo normal favorece a descoberta. O econômico usa períodos de busca menores e mais espaçados para deixar o rádio disponível para outras comunicações.

**Compatibilidade** · MOCUTE-032, TCQI e PS4. A configuração do rádio é compartilhada por todas as posições.

#### Sintaxe

```cpp
static void setDiscoveryMode(DiscoveryMode mode);
```

#### Parâmetros

`mode` (`ES_Joystick::DiscoveryMode`) pode ser `NORMAL`, a opção inicial, ou `ECONOMY`, para reduzir o tempo dedicado à busca.

#### Retorno

`void`. Sem valor de retorno.

#### Exemplo

```cpp
// Reduce scanning while using Wi-Fi | Reduza a frequência das buscas ao usar o Wi-Fi
ES_Joystick::setDiscoveryMode(ES_Joystick::DiscoveryMode::ECONOMY);
```

#### Observações

A escolha vale para todas as posições e pode ser feita antes de `begin()`. O modo econômico ainda procura controles e pode demorar mais para encontrá-los. Para suspender a busca, use `pauseDiscovery()`.

**Métodos relacionados** · [`discoveryMode()`](#discoverymode) · [`pauseDiscovery()`](#pausediscovery) · [`resumeDiscovery()`](#resumediscovery)

### `discoveryMode()`

Lê o modo de busca que a aplicação selecionou. Use essa consulta para mostrar a opção atual em um menu ou guardar a configuração anterior antes de alterá-la temporariamente.

**Compatibilidade** · MOCUTE-032, TCQI e PS4. A configuração do rádio é compartilhada por todas as posições.

#### Sintaxe

```cpp
static DiscoveryMode discoveryMode();
```

#### Parâmetros

Nenhum.

#### Retorno

`ES_Joystick::DiscoveryMode`. Pode ser `NORMAL` ou `ECONOMY`.

#### Exemplo

```cpp
// Keep the current search mode | Guarde o modo de busca atual
auto modo = ES_Joystick::discoveryMode();
```

#### Observações

A escolha entre normal e econômico é preservada quando a busca é pausada. O resultado não indica se o rádio está procurando um dispositivo naquele instante.

**Métodos relacionados** · [`setDiscoveryMode()`](#setdiscoverymode) · [`discoveryActive()`](#discoveryactive) · [`discoveryPaused()`](#discoverypaused)

[Voltar ao índice](#índice)

---

## Diagnóstico da fila de entrada

A **fila** guarda os comandos recebidos entre uma leitura e outra. Se uma animação demora para desenhar e alguns toques desaparecem, consulte os valores abaixo. Use o [exemplo de leitura em lote](../../examples/Joystick/README.md#joystick-batchinput) e desenhe só depois de ler os comandos pendentes.

### `packets()`

Conta os relatórios válidos que o objeto já processou nesta conexão. Use a diferença entre duas leituras para verificar se estão chegando dados novos, mesmo quando os valores dos botões não mudam.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
uint32_t packets() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`uint32_t`. Total processado desde o início da sessão.

#### Exemplo

```cpp
// Inspect processed input reports | Consulte o total de relatórios processados
Serial.println(joystick.packets());
```

#### Observações

A contagem recomeça quando a sessão muda. Um PS4 pode enviar vários relatórios em repouso. No TCQI, zero pode ser normal até o primeiro toque. Para contar ações, use `justPressed()`.

**Métodos relacionados** · [`connected()`](#connected) · [`justPressed()`](#justpressed) · [`dropped()`](#dropped)

### `queueCount()`

Mostra quantos pacotes chegaram e ainda aguardam leitura nesta posição. Se a fila continua crescendo enquanto a aplicação desenha uma tela, há mais dados chegando do que o programa está conseguindo tratar.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
size_t queueCount() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`size_t`. Zero se a fila está vazia ou não há vaga reservada.

#### Exemplo

```cpp
// Read the number of pending reports | Leia a quantidade de relatórios pendentes
Serial.println(joystick.queueCount());
```

#### Observações

Compare o valor antes e depois de `updateBatch()`. Um valor ocasional acima de zero é normal. Observe também se houve descartes para saber se precisa alterar a frequência da leitura.

**Métodos relacionados** · [`updateBatch()`](#updatebatch) · [`queueCapacity()`](#queuecapacity) · [`queuePeak()`](#queuepeak) · [`dropped()`](#dropped)

### `queuePeak()`

Informa a maior quantidade de pacotes que aguardaram juntos na fila desta posição. É útil quando uma demora breve desaparece antes de você conseguir observar a ocupação atual.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
size_t queuePeak() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`size_t`. Máximo observado em pacotes.

#### Exemplo

```cpp
// Read the highest queue occupancy | Leia a maior ocupação observada na fila
Serial.println(joystick.queuePeak());
```

#### Observações

O pico fica associado à posição e pode incluir uma conexão anterior. Se chegar à capacidade máxima, confira se `dropped()` aumentou. Uma fila cheia, sozinha, ainda não confirma perda.

**Métodos relacionados** · [`queueCount()`](#queuecount) · [`queueCapacity()`](#queuecapacity) · [`dropped()`](#dropped)

### `queueCapacity()`

Informa quantos pacotes cabem na fila de cada posição. Use o resultado para mostrar a ocupação como uma fração, por exemplo 3 de 24, sem precisar escrever o limite diretamente no programa.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
static constexpr size_t queueCapacity();
```

#### Parâmetros

Nenhum.

#### Retorno

`size_t`. A capacidade desta edição é 24 pacotes.

#### Exemplo

```cpp
// Read the queue size in packets | Consulte o tamanho da fila em pacotes
Serial.println(ES_Joystick::queueCapacity());
```

#### Observações

Essa função é compartilhada e pode ser chamada antes de conectar. A unidade é pacote de entrada. A quantidade de controles simultâneos é uma configuração diferente.

**Métodos relacionados** · [`queueCount()`](#queuecount) · [`queuePeak()`](#queuepeak) · [`updateBatch()`](#updatebatch)

### `dropped()`

Conta os pacotes de entrada descartados na posição reservada. Se a aplicação demora para voltar a ler o controle, a fila pode atingir o limite e perder dados que diferenciam um toque breve de uma soltura.

**Compatibilidade** · MOCUTE-032, TCQI e PS4.

#### Sintaxe

```cpp
uint32_t dropped() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`uint32_t`. Total de descartes da vaga, inclusive entre conexões.

#### Exemplo

```cpp
// Compare losses before and after a long operation | Compare os descartes antes e depois de uma operação demorada
Serial.println(joystick.dropped());
```

#### Observações

O total se acumula entre conexões na mesma posição. Anote o valor antes de uma operação e compare com o valor posterior. Se crescer, processe os comandos em lote e diminua o trabalho entre leituras.

**Métodos relacionados** · [`queueCount()`](#queuecount) · [`queuePeak()`](#queuepeak) · [`updateBatch()`](#updatebatch)

### `rejected()`

Informa quantas solicitações de abertura de canais de entrada Bluetooth clássico a placa recusou. Uma causa possível é a falta de posição disponível. O número ajuda a investigar por que outro controle não conseguiu entrar.

**Compatibilidade** · Conta tentativas do MOCUTE-032 e do PS4 por Bluetooth clássico. As tentativas do TCQI por BLE ficam fora dessa contagem.

#### Sintaxe

```cpp
uint32_t rejected() const;
```

#### Parâmetros

Nenhum.

#### Retorno

`uint32_t`. Total de recusas de canais de conexão. A contagem é da placa inteira.

#### Exemplo

```cpp
// Read the shared Classic Bluetooth refusal count | Leia o total de recusas do Bluetooth clássico na placa
Serial.println(joystick.rejected());
```

#### Observações

O contador é compartilhado entre todos os objetos, embora a chamada seja feita em uma instância. Uma tentativa de conexão pode envolver mais de um canal. Para investigar perdas após conectar, consulte `dropped()`.

**Métodos relacionados** · [`dropped()`](#dropped) · [`phase()`](#phase) · [`discoveryActive()`](#discoveryactive)

[Voltar ao índice](#índice)

---

## Mais de um controle

A configuração inicial aceita **um controle por vez**, com troca automática entre os três modelos. Se a aplicação precisar de dois a quatro controles simultâneos, veja como habilitar as vagas na [Arduino IDE](../../examples/Joystick/README.md#como-habilitar-mais-vagas-na-arduino-ide) ou no [PlatformIO](../../examples/Joystick/README.md#como-habilitar-mais-vagas-no-platformio).

Use [Joystick-MultiPlayer](../../examples/Joystick/README.md#joystick-multiplayer) para acompanhar cada vaga no Monitor Serial. Para quatro controles por Bluetooth clássico, configure `ES_JOY_PLAYERS` em 4 e `ES_JOY_TCQI` em 0 no arquivo [Config.h](core/Config.h). O perfil BLE aceita um TCQI por vez quando habilitado. Restaure os dois valores para 1 ao voltar ao uso inicial.

```cpp
#include <Arduino.h>
#include <ES32Lab.h>

// One object per channel | Um objeto por canal
ES_Joystick controles[ES_JOY_PLAYERS];

void setup() {
    Serial.begin(115200);
    for (auto& controle : controles) controle.begin();
}

void loop() {
    // Read every channel, even when free | Leia todos os canais, inclusive os livres
    for (auto& controle : controles) {
        controle.update();
        if (controle.justPressed(ES_Joystick::BUTTON1)) Serial.println(controle.player());
    }
}
```

O primeiro objeto a reservar vaga recebe J1. Se esse controle sair, J2 continua com sua vaga e sua cor. Inicie e atualize os objetos na mesma tarefa. A chamada de J1 coordena a descoberta e a comunicação BLE, mesmo quando o controle conectado ocupa outra posição.

[Voltar ao índice](#índice)

---

## Exemplos e painéis

Na Arduino IDE, abra **Arquivo → Exemplos → ES32Lab → Joystick**. O [guia dos 13 exemplos](../../examples/Joystick/README.md) explica o que fazer e o que observar em cada programa.

| Quero aprender a… | Exemplo |
| --- | --- |
| Conectar o controle e ler comandos | [Joystick-SerialMonitor](../../examples/Joystick/README.md#joystick-serialmonitor) |
| Consultar, bloquear, liberar e esquecer controles | [Joystick-PairingManager](../../examples/Joystick/README.md#joystick-pairingmanager) |
| Contar um acionamento por toque | [Joystick-ButtonCounter](../../examples/Joystick/README.md#joystick-buttoncounter) |
| Medir a intensidade dos movimentos | [Joystick-Axes](../../examples/Joystick/README.md#joystick-axes) |
| Ajustar e salvar o perfil | [Joystick-Calibration](../../examples/Joystick/README.md#joystick-calibration) |
| Mostrar a cor de uma posição | [Joystick-PlayerColor](../../examples/Joystick/README.md#joystick-playercolor) |
| Exibir um painel no display | [Joystick-UniversalPanel](../../examples/Joystick/README.md#joystick-universalpanel) |
| Usar vários controles | [Joystick-MultiPlayer](../../examples/Joystick/README.md#joystick-multiplayer) |
| Ler toques rápidos em lote | [Joystick-BatchInput](../../examples/Joystick/README.md#joystick-batchinput) |
| Acionar os motores e a barra de luz | [Joystick-PS4Outputs](../../examples/Joystick/README.md#joystick-ps4outputs) |
| Tocar um bipe no PS4 | [Joystick-PS4Tone](../../examples/Joystick/README.md#joystick-ps4tone) |
| Controlar a busca durante o uso de Wi-Fi | [Joystick-WiFiCoexistence](../../examples/Joystick/README.md#joystick-wificoexistence) |
| Conferir entradas, saídas, bateria, touchpad, sensores e microfone | [Joystick-Diagnostics](../../examples/Joystick/Joystick-Diagnostics/README.md) |

| MOCUTE-032 | TCQI | PS4 |
| :---: | :---: | :---: |
| ![Tela com esquerda e X ativos](docs/images/panel-mocute.webp) | ![Tela com Enter ativo](docs/images/panel-tcqi.webp) | ![Tela com diagonal e X ativos](docs/images/panel-ps4.webp) |

O [guia dos painéis](dashboards/README.md) mostra como incluir o painel universal em outro projeto e manter visíveis os toques rápidos. Veja também o [banco de imagens](docs/images/README.md).

[Voltar ao índice](#índice)

---

## Documentação relacionada

[Controles e pareamento](docs/README.md) · [Guia de diagnóstico](../../examples/Joystick/Joystick-Diagnostics/README.md) · [Exemplos](../../examples/Joystick/README.md) · [Painéis](dashboards/README.md) · [Histórico de versões](CHANGELOG.md) · [ES32Lab](../../README.md)

[Voltar ao índice](#índice)
