| [Documentação da classe ES_Joystick](../../src/ES_Joystick/README.md) · [Índice de métodos](../../src/ES_Joystick/README.md#índice) · [Controles e pareamento](../../src/ES_Joystick/docs/README.md) |
| :---: |

---

# Exemplos da classe ES_Joystick

Para receber o primeiro comando, comece pelo [Monitor Serial](#joystick-serialmonitor). Para ver os botões no display da ES32Lab, abra o [painel universal](#joystick-universalpanel). Para conferir os recursos de um controle antes de usá-lo em um projeto, abra o [diagnóstico](#joystick-diagnostics).

## Índice

| Exemplo | O que você vai aprender | Onde observar |
| --- | --- | --- |
| 01 · [Joystick-SerialMonitor](#joystick-serialmonitor) | Identificar o controle, as setas e os botões | Monitor Serial |
| 02 · [Joystick-ButtonCounter](#joystick-buttoncounter) | Contar acionamentos de um botão | Monitor Serial |
| 03 · [Joystick-Axes](#joystick-axes) | Ler as posições das alavancas e dos gatilhos | Monitor Serial |
| 04 · [Joystick-PlayerColor](#joystick-playercolor) | Escolher a cor da barra do PS4 | Controle e Monitor Serial |
| 05 · [Joystick-UniversalPanel](#joystick-universalpanel) | Exibir os comandos do controle no display | Display e Monitor Serial |
| 06 · [Joystick-MultiPlayer](#joystick-multiplayer) | Separar os comandos de até quatro controles | Monitor Serial |
| 07 · [Joystick-BatchInput](#joystick-batchinput) | Contar toques rápidos entre atualizações da tela | Monitor Serial |
| 08 · [Joystick-PS4Outputs](#joystick-ps4outputs) | Combinar cor e vibração no PS4 | Controle e display |
| 09 · [Joystick-PS4Tone](#joystick-ps4tone) | Tocar e interromper bipes no PS4 | Controle e display |
| 10 · [Joystick-WiFiCoexistence](#joystick-wificoexistence) | Controlar a busca Bluetooth durante o uso do Wi-Fi | Monitor Serial |
| 11 · [Joystick-Calibration](#joystick-calibration) | Ajustar os analógicos e trocar botões | Monitor Serial |
| 12 · [Joystick-Diagnostics](#joystick-diagnostics) | Conferir entradas, saídas, bateria, sensores e microfone | Controle, display e Monitor Serial |
| 13 · [Joystick-PairingManager](#joystick-pairingmanager) | Consultar, bloquear, liberar e esquecer controles | Display e Monitor Serial |

## Como abrir um exemplo

Os 13 exemplos fazem parte da [biblioteca ES32Lab](../../README.md#instalação). Use a edição que inclui a classe ES_Joystick e a dependência `TFT_eSPI_ES32Lab`. Todos os exemplos ficam em `examples/Joystick/`.

1. Conecte a ES32Lab com ESP32 original ao computador pelo cabo USB.
2. Abra a Arduino IDE e escolha **Arquivo → Exemplos → ES32Lab → Joystick**. Se preferir, use **Arquivo → Abrir** e selecione o arquivo `.ino` na pasta do exemplo. Mantenha juntos os arquivos da mesma pasta.
3. Selecione a placa e a porta USB da sua ES32Lab. Para [vários controles](#joystick-multiplayer) ou [Wi-Fi](#joystick-wificoexistence), siga primeiro a preparação indicada no exemplo. Depois clique em **Carregar**.
4. Abra **Ferramentas → Monitor Serial** e escolha **115200**. Quando o exemplo pedir um comando, digite-o no campo de envio e pressione Enter.
5. Quando a busca começar, ligue o [controle escolhido](../../src/ES_Joystick/docs/README.md). O pareamento é com a ES32Lab. Se o controle já estiver conectado a um celular ou computador, desconecte-o desse aparelho antes de tentar.

### Qual botão é B1?

O programa pode usar o mesmo comando para três controles diferentes. A tabela mostra o mapeamento inicial. Se você tiver salvo outra configuração, ela pode alterar a função dos quatro botões principais.

| Comando no programa | PS4 compatível | MOCUTE-032 | TCQI |
| --- | --- | --- | --- |
| `BUTTON1` ou B1 | X | X | Enter, no centro ou no botão avulso |
| `BUTTON2` ou B2 | Círculo | A | — |
| `BUTTON3` ou B3 | Quadrado | iOS | — |
| `BUTTON4` ou B4 | Triângulo | Triângulo | — |
| `START` | OPTIONS | START | — |

Use os dois Minis na horizontal, com o direcional à esquerda. O TCQI envia pulsos curtos. Segurar uma seta ou o botão de Enter produz o mesmo efeito de um toque. Para ajustar uma posição continuamente enquanto segura o direcional, prefira um PS4 compatível ou o MOCUTE em GAME.

---

## Joystick-SerialMonitor

[Abra o exemplo](Joystick-SerialMonitor/Joystick-SerialMonitor.ino) · **Todos os controles**

Confira o nome do controle e os comandos que ele envia antes de usá-lo em sua aplicação.

1. Aguarde a indicação de conexão e o nome do controle. No MOCUTE, toque em X se o programa pedir.
2. Mova o direcional para a direita, solte e toque em B1.
3. Experimente uma diagonal se o controle permitir.

O Monitor Serial mostra `Direita` e depois `Botão 1`. Uma diagonal pode gerar duas linhas. Cada linha marca o início de um comando. O programa continua lendo o controle mesmo enquanto o monitor está em silêncio.

**Métodos usados** · [`begin()`](../../src/ES_Joystick/README.md#begin) · [`update()`](../../src/ES_Joystick/README.md#update) · [`phase()`](../../src/ES_Joystick/README.md#phase) · [`status()`](../../src/ES_Joystick/README.md#status) · [`name()`](../../src/ES_Joystick/README.md#name) · [`justPressed()`](../../src/ES_Joystick/README.md#justpressed)

[Voltar ao índice](#índice)

## Joystick-ButtonCounter

[Abra o exemplo](Joystick-ButtonCounter/Joystick-ButtonCounter.ino) · **Todos os controles**

Conte os acionamentos de B1. A mesma lógica permite confirmar uma opção de menu uma vez por toque, mesmo quando a tecla fica pressionada.

1. Pressione B1, espere um pouco e solte. Observe as mensagens `B1 x 1` e `B1 solto`.
2. Dê mais dois toques. A contagem chega a 3 se você começou do zero.
3. Para experimentar a troca de controle, desligue o atual, espere a busca recomeçar e ligue outro. Pressione o B1 correspondente.

A variável `total` pertence ao programa. A próxima pressão continua a contagem, mesmo após trocar de controle. Reiniciar a placa zera o total. Se o controle se desconectar com um botão apertado, a biblioteca limpa a leitura sem inventar uma soltura.

**Métodos usados** · [`justPressed()`](../../src/ES_Joystick/README.md#justpressed) · [`justReleased()`](../../src/ES_Joystick/README.md#justreleased) · [`connected()`](../../src/ES_Joystick/README.md#connected)

[Voltar ao índice](#índice)

## Joystick-Axes

[Abra o exemplo](Joystick-Axes/Joystick-Axes.ino) · **Todos os controles**

Para controlar um robô móvel, por exemplo, você pode usar X para escolher a direção e Y para dosar a velocidade. Neste exemplo, mova a alavanca devagar e observe os valores no Monitor Serial. Depois solte e confira o retorno ao centro.

| Leitura | Como interpretar |
| --- | --- |
| `X` e `Y` | Alavanca principal. Esquerda e cima usam valores negativos. Direita e baixo usam positivos. A faixa vai de −512 a 511, com centro em 0. |
| `RX` e `RY` | Segunda alavanca do PS4, com os mesmos sentidos e limites. |
| `L2` e `R2` | Gatilhos do PS4, de 0 a 255. Pressione lentamente para conferir se a leitura varia ao longo do curso. |

No MOCUTE, compare **GAME** com **KEY**. Em GAME, a alavanca permite dosar o movimento. Em KEY, as setas geram passos digitais. Se aparecer `?`, mova a alavanca para confirmar o modo. No TCQI os valores também são digitais.

O exemplo imprime os analógicos a cada 150 ms e continua lendo entre as impressões. Para os comandos digitais, imprime as mudanças, inclusive a volta ao centro.

**Métodos usados** · [`x()`](../../src/ES_Joystick/README.md#x) · [`y()`](../../src/ES_Joystick/README.md#y) · [`input()`](../../src/ES_Joystick/README.md#input) · [`modeConfirmed()`](../../src/ES_Joystick/README.md#modeconfirmed)

[Voltar ao índice](#índice)

## Joystick-PlayerColor

[Abra o exemplo](Joystick-PlayerColor/Joystick-PlayerColor.ino) · **PS4 com barra RGB**

Conecte o controle e observe a barra de luz. Com o mapeamento inicial, pressione **X** para vermelho, **círculo** para verde e **quadrado** para azul. **Triângulo** restaura o amarelo de J1.

Em `joystick.playerColor(255, 0, 0)`, os valores correspondem a vermelho, verde e azul, de 0 a 255. A cor fica associada à vaga J1. Se outro PS4 ocupar essa vaga enquanto o programa estiver rodando, a barra dele recebe a mesma cor.

Se o Monitor Serial indicar que solicitou a cor e a barra continuar igual, confira se o modelo oferece controle de cor por Bluetooth.

**Métodos usados** · [`model()`](../../src/ES_Joystick/README.md#model) · [`playerColor()`](../../src/ES_Joystick/README.md#playercolor) · [`resetPlayerColor()`](../../src/ES_Joystick/README.md#resetplayercolor)

[Voltar ao índice](#índice)

## Joystick-UniversalPanel

[Abra o exemplo](Joystick-UniversalPanel/Joystick-UniversalPanel.ino) · **Todos os controles** · [Guia do painel](../../src/ES_Joystick/dashboards/README.md)

O display da ES32Lab mostra o controle conectado em J1. Mova o direcional e toque no botão principal. Observe a seta, o destaque do botão e o total de B1.

| MOCUTE-032 | TCQI | PS4 compatível |
| :---: | :---: | :---: |
| ![Painel do MOCUTE-032](../../src/ES_Joystick/docs/images/panel-mocute.webp) | ![Painel do TCQI](../../src/ES_Joystick/docs/images/panel-tcqi.webp) | ![Painel do PS4](../../src/ES_Joystick/docs/images/panel-ps4.webp) |

No `setup()`, [`panel.begin()`](../../src/ES_Joystick/dashboards/README.md#begin) desmarca o cartão microSD, inicia o display e desenha a tela inicial. Você pode deixar o leitor de cartão vazio. Em seguida, [`joystick.begin(&Serial)`](../../src/ES_Joystick/README.md#begin) inicia o Bluetooth e habilita as mensagens no Monitor Serial.

Durante a execução, [`panel.update()`](../../src/ES_Joystick/dashboards/README.md#update) atualiza os campos que mudaram. A leitura dos botões continua entre os desenhos. Um toque rápido permanece visível por cerca de 270 ms para facilitar a observação. Isso não prolonga o comando enviado ao programa.

Para ver o resumo de conexão, envie `?` no Monitor Serial ou espere cinco segundos. O resumo inclui a ocupação da fila e o total de B1. Desligue o controle e conecte outro para ver a identificação mudar sem zerar o contador.

**Métodos usados** · [`updateBatch()`](../../src/ES_Joystick/README.md#updatebatch) · [`button1()`](../../src/ES_Joystick/README.md#button1) · [`packets()`](../../src/ES_Joystick/README.md#packets)

[Voltar ao índice](#índice)

## Joystick-MultiPlayer

[Abra o exemplo](Joystick-MultiPlayer/Joystick-MultiPlayer.ino) · **MOCUTE-032 e PS4 por Bluetooth clássico**

Cada vaga tem um objeto `ES_Joystick` e um contador de B1. O Monitor Serial identifica as vagas por J1, J2, J3 e J4. A configuração padrão habilita apenas J1.

### Como habilitar mais vagas na Arduino IDE

A biblioteca e o exemplo precisam usar a mesma quantidade de vagas. Definir um valor somente no `.ino` deixa os arquivos da biblioteca com a configuração anterior.

1. Na pasta da ES32Lab, localize [`src/ES_Joystick/core/Config.h`](../../src/ES_Joystick/core/Config.h). Antes de editar, guarde uma cópia em outra pasta.
2. Abra o arquivo original em um editor de texto. Para usar quatro vagas com Bluetooth clássico, troque `#define ES_JOY_PLAYERS 1` por `#define ES_JOY_PLAYERS 4` e `#define ES_JOY_TCQI 1` por `#define ES_JOY_TCQI 0`. Para apenas duas vagas, use `#define ES_JOY_PLAYERS 2`.
3. Salve, abra o exemplo na Arduino IDE e clique em **Carregar**. Confira se aparecem J1 a J4 ou J1 e J2, conforme a configuração escolhida.

Os ajustes afetam todos os programas que usam essa cópia da biblioteca. **Depois do teste, restaure o arquivo original** para voltar a uma vaga e reativar o TCQI.

### Como habilitar mais vagas no PlatformIO

No `platformio.ini`, aplique as definições a todo o ambiente de compilação para que o programa e os arquivos da classe usem a mesma configuração. Para quatro controles Bluetooth clássicos, acrescente as opções abaixo à seção do ambiente desejado. Se já existir `build_flags`, inclua as duas linhas na lista atual.

```ini
build_flags =
    -DES_JOY_PLAYERS=4
    -DES_JOY_TCQI=0
```

Para duas vagas com o perfil TCQI disponível, use apenas `-DES_JOY_PLAYERS=2` com a configuração padrão da classe. Um projeto antigo que usa `ES_JOY_CONTROLES` pode conservar esse nome. Evite definir quantidades diferentes para `ES_JOY_CONTROLES` e `ES_JOY_PLAYERS`.

### Como identificar a origem de cada comando

Ligue um controle por vez e aguarde a conexão antes de ligar o próximo. Com quatro vagas, uma combinação possível é um MOCUTE-032 e três controles compatíveis com PS4. Aperte X em dois deles ao mesmo tempo e solte um de cada vez.

No Monitor Serial, `J1 B1 x 1` indica que o primeiro controle acionou B1 uma vez. `J2 B1 solto` indica que o segundo soltou B1. Se um controle sair, os demais mantêm suas vagas. Um novo controle na vaga livre continua a contagem dela.

**Métodos usados** · [`begin()`](../../src/ES_Joystick/README.md#begin) · [`update()`](../../src/ES_Joystick/README.md#update) · [`connected()`](../../src/ES_Joystick/README.md#connected) · [`justReleased()`](../../src/ES_Joystick/README.md#justreleased)

[Voltar ao índice](#índice)

## Joystick-BatchInput

[Abra o exemplo](Joystick-BatchInput/Joystick-BatchInput.ino) · **Todos os controles**

Enquanto a placa redesenha um menu, o controle pode enviar o toque e a soltura de um botão. Este exemplo simula um intervalo de 20 ms entre atualizações e usa `joystick.updateBatch(12, onInput)` para ler até 12 mensagens de cada vez.

1. Dê dois toques rápidos em B1 e depois mantenha B1 pressionado por dois segundos.
2. No PS4 ou MOCUTE em GAME, observe `B1=3 solturas=2` enquanto segura. Ao soltar, deve aparecer `solturas=3`. No TCQI, a terceira soltura chega automaticamente.
3. Compare os resumos que aparecem a cada segundo.

| Campo | Significado |
| --- | --- |
| `lote` | Maior quantidade de mensagens lidas de uma vez desde o último resumo |
| `fila` | Mensagens que ainda aguardam leitura e capacidade da fila |
| `pico` | Maior ocupação registrada na fila |
| `perdas` | Mensagens descartadas quando a fila ficou cheia |

A biblioteca chama `onInput` para cada leitura, na ordem em que chegou. Conte os toques dentro dessa função. Chamar `update()` ali iniciaria uma nova leitura durante o processamento da anterior.

**Métodos usados** · [`updateBatch()`](../../src/ES_Joystick/README.md#updatebatch) · [`queueCount()`](../../src/ES_Joystick/README.md#queuecount) · [`queueCapacity()`](../../src/ES_Joystick/README.md#queuecapacity) · [`queuePeak()`](../../src/ES_Joystick/README.md#queuepeak) · [`dropped()`](../../src/ES_Joystick/README.md#dropped)

[Voltar ao índice](#índice)

## Joystick-PS4Outputs

[Abra o exemplo](Joystick-PS4Outputs/Joystick-PS4Outputs.ino) · **PS4 com barra RGB e motores de vibração**

Em um painel de automação, a cor pode indicar o modo de operação e um pulso de vibração pode confirmar a seleção. Neste exemplo, você aciona as duas funções pelos botões do PS4.

1. Toque em **L1** e depois em **R1**, com um segundo de pausa. Cada motor recebe um pulso de 360 ms. Observe as barras no display e sinta a diferença nas mãos.
2. Toque em **triângulo** para acionar os dois por 1,8 segundo. Enquanto vibram, aperte **X**. A barra deve mudar de cor e a vibração deve terminar no tempo previsto.
3. Toque em **triângulo** novamente e logo depois em **círculo** para interromper a vibração.
4. A cada toque em **X**, a cor passa por vermelho, verde e azul. **Quadrado** restaura a cor de J1, amarela por padrão.

Em `joystick.vibrate(150, 180, 1800)`, os dois primeiros valores ajustam a intensidade dos motores esquerdo e direito. O último é a duração em milissegundos. Compare os comandos mostrados no display com a resposta física do controle.

**Métodos usados** · [`setRGB()`](../../src/ES_Joystick/README.md#setrgb) · [`vibrate()`](../../src/ES_Joystick/README.md#vibrate) · [`stopVibration()`](../../src/ES_Joystick/README.md#stopvibration) · [`leftMotor()`](../../src/ES_Joystick/README.md#leftmotor) · [`rightMotor()`](../../src/ES_Joystick/README.md#rightmotor)

[Voltar ao índice](#índice)

## Joystick-PS4Tone

[Abra o exemplo](Joystick-PS4Tone/Joystick-PS4Tone.ino) · **PS4 com alto-falante compatível**

Retire o fone de ouvido do controle. Comece por **X** para ouvir o bipe de `joystick.tone(1000, 200)`. O primeiro número indica a frequência em hertz e o segundo, o tempo em milissegundos.

| Botão | Som ou ação |
| --- | --- |
| X | 1.000 Hz por 200 ms |
| Quadrado | 500 Hz por 400 ms, mais grave |
| Triângulo | 1.500 Hz por 400 ms, mais agudo |
| R1 | 800 Hz por 1.800 ms |
| L1 durante o som | Alterna a cor entre azul e amarelo e aciona os motores por 360 ms |
| Círculo | Interrompe o som |

Toque em **R1** e depois em **L1** enquanto o som toca. Repita com **R1** seguido de **triângulo**. O som agudo substitui o anterior e termina sozinho.

O painel mostra a frequência solicitada e o estado da reprodução na placa. Se aparecer `Som ativo` e você não ouvir o bipe, verifique se a versão do controle permite acionar o alto-falante por Bluetooth.

**Métodos usados** · [`tone()`](../../src/ES_Joystick/README.md#tone) · [`noTone()`](../../src/ES_Joystick/README.md#notone) · [`toneActive()`](../../src/ES_Joystick/README.md#toneactive)

[Voltar ao índice](#índice)

## Joystick-WiFiCoexistence

[Abra o exemplo](Joystick-WiFiCoexistence/Joystick-WiFiCoexistence.ino) · **Todos os controles**

Aprenda a pausar a busca por novos controles enquanto a ES32Lab se comunica por Wi-Fi. A pausa vale para todas as vagas e o controle conectado continua respondendo.

### Preparação

1. Para acompanhar a busca com um controle conectado, [habilite duas vagas](#como-habilitar-mais-vagas-na-arduino-ide) com `ES_JOY_PLAYERS` em `2`. Neste exemplo, mantenha `ES_JOY_TCQI` em `1`. Com uma única vaga já ocupada, a biblioteca interrompe a busca por novos controles.
2. Use **Arquivo → Salvar como** para criar uma cópia local. Preencha `WIFI_SSID` com o nome da rede e `WIFI_PASSWORD` com a senha, entre as aspas. Com o nome vazio, o Wi-Fi permanece desligado. Antes de compartilhar a cópia, remova esses dados.
3. Com o nome da rede preenchido e duas vagas, o programa ultrapassa o espaço da partição padrão. Em uma ES32Lab com 4 MB de memória flash, guarde primeiro os arquivos importantes da placa, pois mudar a divisão da memória pode afetar os dados gravados. Depois selecione **Ferramentas → Partition Scheme → No OTA (2MB APP/2MB SPIFFS)**. Essa opção permite carregar pelo cabo USB e desativa a atualização pela rede.

### Teste no Monitor Serial

Carregue o exemplo e conecte apenas J1. Aguarde `Wi-Fi=conectado`. Deixe J2 livre e envie uma letra de cada vez.

| Letra | O que observar |
| --- | --- |
| `p` | Pausa a busca. Toque em B1 e veja a contagem de J1 aumentar. |
| `r` | Retoma a busca se houver vaga livre. |
| `e` | Seleciona o modo econômico, com buscas mais curtas no Bluetooth clássico. |
| `n` | Volta ao modo normal. |
| `s` | Mostra o resumo imediatamente. Ele também aparece a cada dois segundos. |

`busca pausada` indica a sua escolha. `ativa` mostra se a placa está procurando naquele instante. A busca pode levar um momento para parar. Um controle Bluetooth clássico já conhecido ainda pode iniciar a reconexão por conta própria.

Ao terminar, restaure a configuração de vagas que usava antes.

**Métodos usados** · [`pauseDiscovery()`](../../src/ES_Joystick/README.md#pausediscovery) · [`resumeDiscovery()`](../../src/ES_Joystick/README.md#resumediscovery) · [`setDiscoveryMode()`](../../src/ES_Joystick/README.md#setdiscoverymode) · [`discoveryPaused()`](../../src/ES_Joystick/README.md#discoverypaused) · [`discoveryActive()`](../../src/ES_Joystick/README.md#discoveryactive)

[Voltar ao índice](#índice)

## Joystick-Calibration

[Abra o exemplo](Joystick-Calibration/Joystick-Calibration.ino) · **PS4 ou MOCUTE-032 em GAME**

Use este exemplo se a leitura da alavanca em repouso ficar fora de zero ou se o valor não chegar ao limite na borda. O TCQI tem direcional digital e dispensa esse ajuste.

1. No MOCUTE em GAME, mova a alavanca uma vez e solte. No PS4, deixe as duas soltas.
2. Envie `c` no Monitor Serial para medir o centro. Deixe as alavancas em repouso por alguns instantes.
3. Envie `m` **antes de mover**. Faça uma volta completa pela borda com cada alavanca e solte.
4. Envie `a` para aplicar o ajuste na memória temporária. Se aparecer `Confira os extremos`, percorra novamente as bordas e repita `a`. Se mudar para KEY durante a coleta, volte a GAME e recomece com `c`.
5. Compare os números. Em `X=128->0`, o controle enviou 128 e a classe interpretou a posição como centro. Verifique o retorno a zero e o alcance dos dois lados.

| Letra | O que acontece depois da medição |
| --- | --- |
| `t` | Troca B1 com B2 temporariamente. Com o mapa inicial do PS4, X passa a mostrar B2 e círculo mostra B1. Envie `t` de novo para desfazer. |
| `d` | Cancela a coleta e volta aos valores padrão na memória temporária. O perfil salvo continua intacto. |
| `s` | Salva na placa os ajustes atuais desse controle, inclusive a troca de botões, para a próxima conexão. |

**Só envie `s` quando quiser guardar o ajuste.** Para conferir a gravação, desconecte e reconecte o controle à mesma placa e verifique a leitura.

**Métodos usados** · [`rawAxes()`](../../src/ES_Joystick/README.md#rawaxes) · [`calibration()`](../../src/ES_Joystick/README.md#calibration) · [`setCalibration()`](../../src/ES_Joystick/README.md#setcalibration) · [`resetCalibration()`](../../src/ES_Joystick/README.md#resetcalibration) · [`saveCalibration()`](../../src/ES_Joystick/README.md#savecalibration)

[Voltar ao índice](#índice)

## Joystick-Diagnostics

[Abra o exemplo](Joystick-Diagnostics/Joystick-Diagnostics.ino) · **Todos os controles** · [Guia das sete telas](Joystick-Diagnostics/README.md)

Descubra quais funções o seu controle oferece. As telas disponíveis dependem do modelo. No PS4, veja a [bateria e a recarga](Joystick-Diagnostics/README.md#bateria-do-ps4) no alto das sete telas. Envie `?` pelo Monitor Serial para conferir a linha `BATTERY`.

1. Comece com as setas e os botões. Confira cada comando no display.
2. No PS4, use **OPTIONS** para passar por botões, analógicos e gatilhos, touchpad, saídas, resumo, sensores e microfone. No MOCUTE, **START** alterna entre botões, analógico e resumo.
3. No TCQI, use `1` para botões e `5` para resumo pelo Monitor Serial. Também é possível escolher as telas disponíveis dos demais controles pelo número.
4. Para testar o som do PS4, vá à tela `4`, retire os fones e toque em **triângulo**. A seta para cima confirma que ouviu e a seta para baixo registra que não ouviu.
5. Ao terminar, envie `?` no Monitor Serial antes de desligar o controle para consultar o relatório da conexão atual.

O [guia de diagnóstico](Joystick-Diagnostics/README.md) explica como conferir os dois dedos no touchpad, separar os motores, verificar os seis eixos de movimento e observar o nível do microfone de um headset.

**Métodos usados** · [`input()`](../../src/ES_Joystick/README.md#input) · [`touch()`](../../src/ES_Joystick/README.md#touch) · [`motion()`](../../src/ES_Joystick/README.md#motion) · [`startMicrophoneTest()`](../../src/ES_Joystick/README.md#startmicrophonetest) · [`microphone()`](../../src/ES_Joystick/README.md#microphone)

[Voltar ao índice](#índice)

## Joystick-PairingManager

[Abra o exemplo](Joystick-PairingManager/Joystick-PairingManager.ino) · [Código do painel](Joystick-PairingManager/PairingPanel.h) · **Todos os controles** · [Guia de pareamentos](../../src/ES_Joystick/README.md#gerenciamento-de-pareamentos)

No display da ES32Lab, acompanhe a conexão e confira qual controle está selecionado. Envie os comandos pelo Monitor Serial a **115200**, **um de cada vez**, e aguarde a resposta. Você pode consultar a lista mesmo com os controles desligados.

### Como ler o painel de pareamentos

| Campo no display | Como interpretar |
| --- | --- |
| `B1 x 3` | A placa recebeu três acionamentos de [B1](#qual-botão-é-b1) desde o início do programa. A contagem continua ao trocar de controle e volta a zero ao reiniciar a placa. |
| `Conectado #02` | Indica qual controle está enviando comandos. Quando a posição está livre, acompanhe a busca nessa linha. |
| Lista central | Mostra **até três entradas**, com o número, o modelo e o estado de cada controle. Têm prioridade o conectado e o selecionado, seguidos pelos bloqueados. Envie `L` para consultar a lista completa no Monitor Serial. |
| `>#13` | A marca `>` indica o controle selecionado para a próxima ação individual. Na seleção automática, acompanha o controle ativo. |
| `CONECTADO`, `LIBERADO` ou `BLOQUEADO` | O controle está em uso, pode se conectar ou está impedido de operar a placa, respectivamente. |
| Rodapé | Exibe avisos, pedidos de confirmação e o resultado das operações. |

Por exemplo, se a tela mostra `Conectado #02` e a marca `>` está em `#13`, o controle 02 continua enviando comandos. O pedido de bloqueio `B` vale para o 13. Para voltar a selecionar o controle conectado, envie `A`.

### Como bloquear um controle e depois liberá-lo

1. [Conecte o controle](../../src/ES_Joystick/README.md#como-parear-o-controle), toque em B1 e confira se o contador do display aumenta. Envie `L` e anote o número da linha que indica a posição em uso. Se for um TCQI usado em uma versão anterior à 0.25.0, conecte-o uma vez para aparecer na lista.
2. Envie `A` para escolher o controle atual e depois `B`. A placa guarda o bloqueio e encerra a conexão. Envie `L` novamente para conferir a mudança.
3. Para liberar o controle, digite o número da lista com `#` e dois algarismos, como `#02` ou `#13`. Pressione Enter. Confira se a marca `>` está ao lado do número escolhido e envie `U`.
4. [Reconecte o controle](../../src/ES_Joystick/README.md#como-parear-o-controle) e toque em B1. Se quiser passar a operar sobre o controle conectado, envie `A`.

### Comandos do Monitor Serial

| Envie | Efeito |
| --- | --- |
| `?` | Exibe a ajuda. |
| `L` | Lista os cadastros e bloqueios da ES_Joystick. |
| `A` | Seleciona o controle conectado. É a opção inicial. |
| `#02` | Seleciona o cadastro 02 mesmo se o controle estiver desligado. Substitua 02 pelo número mostrado na sua placa. |
| `D` | Desconecta o controle selecionado se ele estiver ativo. Ele pode voltar a se conectar. |
| `B` | Bloqueia o controle selecionado. |
| `U` | Libera o número selecionado. |
| `F` | Solicita a remoção do pareamento selecionado. |
| `T` | Solicita a remoção dos pareamentos de todos os controles cadastrados na classe. |
| `!` | Confirma o pedido de remoção que aparece no monitor. |

### Como esquecer apenas um controle

Desligue o controle para evitar que tente se conectar de novo. Envie `L`, localize o aparelho e selecione o número dele. Por exemplo, se o PS4 desejado for `#02`, envie `#02` e depois `F`. Confira o aviso. Se o número e o modelo estiverem corretos, envie `!` em até **15 segundos**. Para cancelar, envie `L` ou deixe o tempo acabar. Uma mudança de conexão também cancela o pedido pendente.

Depois da conclusão, consulte a lista com `L`. Se o controle estava bloqueado, o bloqueio permanece visível. Para voltar a usá-lo, selecione o número bloqueado, envie `U` e faça o [primeiro pareamento](../../src/ES_Joystick/README.md#como-parear-o-controle) novamente. As calibrações salvas são preservadas.

**O comando `T` inclui todos os controles cadastrados**, mesmo com um número selecionado. Se a operação falhar, consulte a lista com `L` antes de tentar novamente. Alguns controles podem já ter sido esquecidos.

**Métodos usados** · [`pairingCapacity()`](../../src/ES_Joystick/README.md#pairingcapacity) · [`pairing()`](../../src/ES_Joystick/README.md#pairing) · [`pairingId()`](../../src/ES_Joystick/README.md#pairingid) · [`disconnect()`](../../src/ES_Joystick/README.md#disconnect) · [`block()`](../../src/ES_Joystick/README.md#block) · [`unblock()`](../../src/ES_Joystick/README.md#unblock) · [`forget()`](../../src/ES_Joystick/README.md#forget) · [`forgetAll()`](../../src/ES_Joystick/README.md#forgetall) · [`pairingStatus()`](../../src/ES_Joystick/README.md#pairingstatus)

[Voltar ao índice](#índice)
