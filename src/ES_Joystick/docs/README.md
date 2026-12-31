| [Documentação da classe ES_Joystick](../README.md) · [Exemplos](../../../examples/Joystick/README.md) · [Painéis](../dashboards/README.md) · [Banco de imagens](images/README.md) |
| :---: |

---

# Controles compatíveis e pareamento

A classe `ES_Joystick` identifica o controle conectado. Em um menu de automação, por exemplo, você pode usar as setas para escolher uma saída e B1 para confirmar. Esse mesmo programa funciona com os três modelos abaixo.

| [MOCUTE-032](#mocute-032) | [TCQI](#tcqi) | [PS4](#ps4) |
| :---: | :---: | :---: |
| [![Mini MOCUTE-032 com alavanca, START e quatro botões](images/mocute-032-128.webp)](#mocute-032) | [![TCQI com quatro setas em anel, botão central e botão avulso](images/tcqi-128.webp)](#tcqi) | [![Controle compatível com PS4 com dois analógicos e touchpad](images/ps4-compativel-128.webp)](#ps4) |
| Alavanca com movimento proporcional em GAME | Uma ação por toque | Dois analógicos, gatilhos e recursos adicionais |
| Bluetooth clássico | Bluetooth de baixa energia (BLE) | Bluetooth clássico |

## Índice

1. [Primeira conexão](#primeira-conexão)
2. [Mapa de comandos](#mapa-de-comandos)
3. [MOCUTE-032](#mocute-032)
4. [TCQI](#tcqi)
5. [PS4](#ps4) · [Recursos e métodos](#recursos-e-métodos-do-ps4)
6. [Dúvidas de pareamento](#dúvidas-de-pareamento)

## Primeira conexão

1. Conecte a ES32Lab ao computador pelo cabo USB.
2. Na Arduino IDE, abra **Arquivo → Exemplos → ES32Lab → Joystick → Joystick-UniversalPanel**. Selecione a placa e a porta e clique em **Carregar**.
3. Quando o display mostrar `Procurando...`, ligue um controle seguindo as instruções do [MOCUTE-032](#mocute-032), do [TCQI](#tcqi) ou do [PS4](#ps4). O controle se conecta diretamente à ES32Lab. Deixe-o desconectado do computador e do celular.
4. Confira o nome no display, pressione uma direção e toque no botão principal. A seta deve acender e o contador de B1 deve aumentar.

Para acompanhar os comandos sem usar o display, abra [Joystick-SerialMonitor](../../../examples/Joystick/README.md#joystick-serialmonitor) e selecione **115200** no Monitor Serial. Para testar cada função do controle, abra [Joystick-Diagnostics](../../../examples/Joystick/Joystick-Diagnostics/README.md).

[Voltar ao índice](#índice)

## Mapa de comandos

Estas são as funções iniciais dos botões. A coluna da esquerda mostra o que consultar no programa depois de chamar [`joystick.update()`](../README.md#update).

| Comando | MOCUTE-032 | TCQI | PS4 |
| --- | --- | --- | --- |
| [`up()`](../README.md#up), [`down()`](../README.md#down), [`left()`](../README.md#left), [`right()`](../README.md#right) | Alavanca | Setas do anel | Direcional ou analógico esquerdo |
| B1 · [`button1()`](../README.md#button1) | X | Centro ou botão avulso | X |
| B2 · [`button2()`](../README.md#button2) | A | — | Círculo |
| B3 · [`button3()`](../README.md#button3) | iOS | — | Quadrado |
| B4 · [`button4()`](../README.md#button4) | Triângulo | — | Triângulo |
| Início · [`start()`](../README.md#start) | START | — | OPTIONS |

Para executar uma ação uma única vez por toque, use [`joystick.justPressed(ES_Joystick::BUTTON1)`](../README.md#justpressed). Para saber se o botão continua apertado, consulte [`joystick.button1()`](../README.md#button1). Para detectar a soltura, use [`joystick.justReleased(ES_Joystick::BUTTON1)`](../README.md#justreleased). No TCQI, a soltura chega automaticamente, mesmo que você mantenha o dedo no botão.

O [exemplo de calibração](../../../examples/Joystick/README.md#joystick-calibration) permite trocar a função dos botões principais no MOCUTE-032 e no PS4. Se você salvar a troca, a mesma placa recupera o ajuste para aquele controle ao reconectar.

[Voltar ao índice](#índice)

## MOCUTE-032

Segure o Mini na horizontal, com a **alavanca à esquerda** e os quatro botões à direita. Nessa posição, o triângulo fica em cima, X embaixo, iOS à esquerda e A à direita. START fica no meio.

1. Coloque a chave lateral em **GAME**. Segure **START** até o LED piscar e solte.
2. Se aparecer `Toque X no Mini`, pressione X uma vez. Esse toque já pode contar como B1.
3. Mova a alavanca e solte. Teste os quatro botões e depois troque a posição da chave.
4. Para desligar, segure START até o LED apagar. Para reconectar, ligue novamente com START.

| Posição | Comportamento | Quando usar |
| --- | --- | --- |
| **GAME** | [`x()`](../README.md#x) e [`y()`](../README.md#y) variam conforme a inclinação da alavanca. | Ajustar a velocidade e a direção de um robô móvel. |
| **KEY** | A alavanca envia direções digitais, sem posições intermediárias. | Navegar pelas opções de um menu. |

A posição da chave aparece em [`mode()`](../README.md#mode). Se o painel indicar `?` ou [`modeConfirmed()`](../README.md#modeconfirmed) ainda retornar `false`, mova a alavanca para confirmar o modo.

Se a posição dos botões for diferente no seu controle, confira primeiro a [tela 1 do diagnóstico](../../../examples/Joystick/Joystick-Diagnostics/README.md#botões-e-setas). Para ajustar a alavanca, volte a GAME, mova-a e solte antes de [medir o centro](../../../examples/Joystick/README.md#joystick-calibration).

[Voltar ao índice](#índice)

## TCQI

Use o controle na horizontal, com o **anel à esquerda** e o **botão avulso à direita**.

1. Passe a chave para **ON** perto da ES32Lab e aguarde a conexão.
2. Toque uma vez em cada seta. Depois toque no centro do anel e no botão avulso. Os dois botões enviam o mesmo **Enter**. O programa recebe dois acionamentos de B1 e não consegue distinguir qual botão você usou.
3. Para desligar, passe a chave para **OFF**. Para reconectar, aguarde a placa voltar a procurar e passe a chave para ON.

**O TCQI envia pulsos curtos.** Se você mantiver a seta para a direita apertada, o programa receberá um toque seguido da soltura. Para avançar mais uma posição, solte e pressione novamente. O mesmo vale para Enter. Se a aplicação precisa saber por quanto tempo a direção permanece pressionada, prefira o MOCUTE-032 em GAME ou um PS4 compatível.

Para avançar um item por toque, use [`joystick.justPressed(ES_Joystick::RIGHT)`](../README.md#justpressed). Se o pulso for mais rápido que o desenho da tela, confira os contadores da [tela 1 do diagnóstico](../../../examples/Joystick/Joystick-Diagnostics/README.md#botões-e-setas). O exemplo [Joystick-BatchInput](../../../examples/Joystick/README.md#joystick-batchinput) mostra como processar cada toque antes de atualizar o display.

[Voltar ao índice](#índice)

## PS4

**Primeiro pareamento ou troca de placa**

1. Deixe o controle desligado e sem cabo. Aguarde a ES32Lab começar a procurar.
2. Segure **SHARE** e, sem soltar, pressione também **PS**, o botão central. Quando a barra de luz começar a piscar rapidamente, solte os dois.
3. Aguarde `Conectado`. Teste as setas e pressione X para conferir B1.

**Para voltar à mesma placa**, toque apenas em **PS**. Para desligar, mantenha PS pressionado até a luz apagar.

Em controles compatíveis com PS4, os botões podem funcionar mesmo que a barra de luz permaneça branca, um motor não vibre ou o alto-falante fique em silêncio. Também pode haver diferenças de precisão entre os gatilhos e de resposta do touchpad. Confira os recursos que seu projeto usa com o [diagnóstico](../../../examples/Joystick/Joystick-Diagnostics/README.md).

### Recursos e métodos do PS4

Os exemplos abaixo usam um objeto chamado `joystick`. Em [`pressed()`](../README.md#pressed), passe o nome do botão com o prefixo `ES_Joystick::`, como em `joystick.pressed(ES_Joystick::L1)`. Para reagir uma vez por toque, use [`justPressed()`](../README.md#justpressed) com o mesmo botão.

| Recurso | Como usar na classe | Tela de diagnóstico |
| --- | --- | --- |
| Quatro setas e diagonais | [`up()`](../README.md#up), [`down()`](../README.md#down), [`left()`](../README.md#left) e [`right()`](../README.md#right). Duas direções podem ficar ativas juntas. O direcional tem prioridade sobre o analógico esquerdo. | [1 · Botões e setas](../../../examples/Joystick/Joystick-Diagnostics/README.md#botões-e-setas) |
| X, círculo, quadrado e triângulo | [`button1()`](../README.md#button1), [`button2()`](../README.md#button2), [`button3()`](../README.md#button3) e [`button4()`](../README.md#button4), nessa ordem. | [1 · Botões](../../../examples/Joystick/Joystick-Diagnostics/README.md#botões-e-setas) |
| OPTIONS, SHARE e PS | [`start()`](../README.md#start) lê OPTIONS. Use [`pressed()`](../README.md#pressed) com `SHARE` ou `PS_BUTTON` para os outros dois. | [1 · Botões](../../../examples/Joystick/Joystick-Diagnostics/README.md#botões-e-setas) |
| Botões superiores L1 e R1 | [`pressed()`](../README.md#pressed) com `L1` ou `R1`. | [1 · Botões](../../../examples/Joystick/Joystick-Diagnostics/README.md#botões-e-setas) |
| Cliques das alavancas L3 e R3 | [`pressed()`](../README.md#pressed) com `L3` ou `R3`. | [1 · Botões](../../../examples/Joystick/Joystick-Diagnostics/README.md#botões-e-setas) |
| Analógico esquerdo | [`x()`](../README.md#x) e [`y()`](../README.md#y), de −512 a 511, com centro em zero. | [2 · Analógicos](../../../examples/Joystick/Joystick-Diagnostics/README.md#analógicos-e-gatilhos) |
| Analógico direito | [`input().rx`](../README.md#input) e [`input().ry`](../README.md#input), na mesma escala do esquerdo. | [2 · Analógicos](../../../examples/Joystick/Joystick-Diagnostics/README.md#analógicos-e-gatilhos) |
| Gatilhos L2 e R2 | [`pressed()`](../README.md#pressed) com `L2` ou `R2` lê o botão. [`input().l2`](../README.md#input) e [`input().r2`](../README.md#input) informam a pressão de 0 a 255. | [1 · Botões](../../../examples/Joystick/Joystick-Diagnostics/README.md#botões-e-setas) e [2 · Gatilhos](../../../examples/Joystick/Joystick-Diagnostics/README.md#analógicos-e-gatilhos) |
| Bateria e recarga | Use [`batteryLevel()`](../README.md#batterylevel) para obter a porcentagem estimada e [`battery()`](../README.md#battery) para consultar o cabo e a recarga. A disponibilidade depende do controle. | [Todas as telas do PS4](../../../examples/Joystick/Joystick-Diagnostics/README.md#bateria-do-ps4) |
| Touchpad com até dois dedos | Consulte [`touch().point(0)`](../README.md#touch) e [`touch().point(1)`](../README.md#touch). Cada ponto tem `active`, `x`, `y` e `id`. Confira ambos, pois o segundo dedo pode ficar sozinho. | [3 · Toque](../../../examples/Joystick/Joystick-Diagnostics/README.md#touchpad-e-clique) |
| Clique físico do touchpad | Use [`pressed()`](../README.md#pressed) com `TOUCHPAD`. Um toque leve na superfície e o clique são ações independentes. | [3 · Clique](../../../examples/Joystick/Joystick-Diagnostics/README.md#touchpad-e-clique) |
| Barra de luz RGB | [`playerColor(r, g, b)`](../README.md#playercolor) define a cor associada à vaga. [`setRGB(r, g, b)`](../README.md#setrgb) envia uma cor para a conexão atual. [`autoRGB(true)`](../README.md#autorgb) volta à cor automática. | [4 · Saídas](../../../examples/Joystick/Joystick-Diagnostics/README.md#saídas) |
| Motores esquerdo e direito | [`vibrate()`](../README.md#vibrate) recebe as duas intensidades e a duração em milissegundos. [`stopVibration()`](../README.md#stopvibration) interrompe os dois. | [4 · Saídas](../../../examples/Joystick/Joystick-Diagnostics/README.md#saídas) |
| Bipe no alto-falante | [`tone(1000, 200)`](../README.md#tone) pede um bipe de 1.000 Hz por 200 ms. [`noTone()`](../README.md#notone) interrompe o som. | [4 · Saídas](../../../examples/Joystick/Joystick-Diagnostics/README.md#saídas) |
| Acelerômetro | [`motion().accel`](../README.md#motion) fornece os três eixos. Incline o controle e observe como a gravidade afeta a leitura. | [6 · Sensores](../../../examples/Joystick/Joystick-Diagnostics/README.md#acelerômetro-e-giroscópio) |
| Giroscópio | [`motion().gyro`](../README.md#motion) informa o giro nos três eixos. Gire o controle e pare para observar a resposta. | [6 · Sensores](../../../examples/Joystick/Joystick-Diagnostics/README.md#acelerômetro-e-giroscópio) |
| Microfone de um headset conectado ao PS4 | [`startMicrophoneTest()`](../README.md#startmicrophonetest) inicia a medição por 15 segundos. [`microphone()`](../README.md#microphone) informa o nível e o pico de 0 a 100, sem gravar a voz. [`stopMicrophoneTest()`](../README.md#stopmicrophonetest) encerra antes do prazo. | [7 · Microfone](../../../examples/Joystick/Joystick-Diagnostics/README.md#microfone-do-headset) |

Para ouvir o bipe no [diagnóstico](../../../examples/Joystick/Joystick-Diagnostics/README.md#saídas), retire o fone, abra a tela **4** e aperte **triângulo**. Confirme com **↑** se ouviu ou **↓** se ficou em silêncio. O programa só consegue confirmar que aceitou o pedido. A resposta física depende do controle.

Para testar o microfone, termine o bipe, conecte o headset ao controle e abra a tela **7**. Quando aparecer `Fone com microfone`, pressione **X** uma vez. Alterne fala e silêncio. No final, confira o [resumo da sessão na tela 5](../../../examples/Joystick/Joystick-Diagnostics/README.md#resumo-e-relatório).

[Voltar ao índice](#índice)

## Dúvidas de pareamento

### Como trocar de controle sem reiniciar a placa?

Nos exemplos de uma só vaga, desligue o controle atual e aguarde `Procurando...`. Ligue o próximo e confirme a resposta de B1. No [painel universal](../dashboards/README.md), a contagem continua de onde parou. Para receber comandos simultâneos, veja o [exemplo com vários controles](../../../examples/Joystick/README.md#joystick-multiplayer).

### O que muda em outra ES32Lab?

Desligue a placa anterior para impedir que o controle volte a ela. Carregue o exemplo na nova placa e repita a primeira conexão. No MOCUTE use START, no TCQI use ON e no PS4 use SHARE e PS juntos. A calibração salva na placa anterior permanece nela.

### Qual é a diferença entre a vaga e o cadastro do controle?

[`player()`](../README.md#player) indica a vaga atual, como J1. [`deviceId()`](../README.md#deviceid) identifica o cadastro local de um controle Bluetooth clássico, como `#02`. Um mesmo controle pode ocupar outra vaga na próxima conexão. As cores padrão correspondem às vagas. J1 é amarelo, J2 azul, J3 verde e J4 violeta.

### A luz pisca, mas o painel continua procurando. Como proceder?

1. Carregue o controle, aproxime-o da placa e desconecte-o de outros aparelhos. Verifique se há uma vaga livre.
2. Desligue o controle e repita a sequência do modelo. Para o PS4, se um toque em PS não bastar, desligue-o e repita SHARE e PS juntos. Para o MOCUTE, fique atento ao pedido de X.
3. Se estiver usando o [exemplo com Wi-Fi](../../../examples/Joystick/README.md#joystick-wificoexistence), confira se a busca foi pausada. [`discoveryPaused()`](../README.md#discoverypaused) mostra essa condição e [`resumeDiscovery()`](../README.md#resumediscovery) permite retomar a procura.

### O controle conectou, mas um recurso falhou. Devo parear de novo?

Comece pelas setas e B1. Se responderem, abra o [diagnóstico](../../../examples/Joystick/Joystick-Diagnostics/README.md) e teste o recurso separadamente. Por exemplo, pressione cada gatilho lentamente e tente manter um valor intermediário. Se o clique do touchpad responder, verifique também o movimento dos dedos. Um controle genérico pode oferecer apenas parte desses recursos.

[Voltar ao índice](#índice) · [Todos os exemplos](../../../examples/Joystick/README.md) · [Guia dos painéis](../dashboards/README.md) · [Banco de imagens](images/README.md)
