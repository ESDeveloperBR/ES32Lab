| [Todos os exemplos](../README.md#joystick-diagnostics) · [Índice de métodos](../../../src/ES_Joystick/README.md#índice) · [Controles e pareamento](../../../src/ES_Joystick/docs/README.md) |
| :---: |

---

# Joystick-Diagnostics

O [exemplo de diagnóstico](Joystick-Diagnostics.ino) permite testar um controle por vez. O display da ES32Lab mostra quais comandos chegaram à placa. Para conferir a luz, a vibração e o som, observe o próprio controle e registre o que percebeu.

**Quer ouvir o bipe do PS4?** Retire o fone de ouvido, abra a [tela 4](#saídas) e pressione **triângulo**. Use a seta para cima se ouviu e a seta para baixo se ficou em silêncio.

## Índice

**PS4** · [Bateria em todas as telas](#bateria-do-ps4)

| Tela | Recurso | PS4 | MOCUTE-032 | TCQI |
| --- | --- | :---: | :---: | :---: |
| 1 | [Botões e setas](#botões-e-setas) | Sim | GAME e KEY | Sim |
| 2 | [Analógicos e gatilhos](#analógicos-e-gatilhos) | Sim | Analógico em GAME | — |
| 3 | [Touchpad e clique](#touchpad-e-clique) | Sim | — | — |
| 4 | [Saídas](#saídas) | Sim | — | — |
| 5 | [Resumo e relatório](#resumo-e-relatório) | Sim | Sim | Sim |
| 6 | [Acelerômetro e giroscópio](#acelerômetro-e-giroscópio) | Sim | — | — |
| 7 | [Microfone do headset](#microfone-do-headset) | Sim | — | — |

A tabela indica os testes disponíveis em cada modelo. Para navegar por um menu, comece pelas telas 1 e 5. Se pretende ajustar a velocidade de um robô com a alavanca, confira também o centro e o alcance na tela 2. Mesmo em controles parecidos, a resposta de cada recurso pode variar.

## Como começar

1. Na Arduino IDE, abra **Arquivo → Exemplos → ES32Lab → Joystick → Joystick-Diagnostics**. Se abrir a pasta diretamente, mantenha [`DiagnosticState.h`](DiagnosticState.h) e [`DiagnosticPanel.h`](DiagnosticPanel.h) junto ao [`.ino`](Joystick-Diagnostics.ino) da mesma versão.
2. Selecione a placa e a porta USB e clique em **Carregar**. Aguarde o painel de diagnóstico. Se quiser acompanhar os números, abra **Ferramentas → Monitor Serial** a **115200**.
3. Ligue apenas o controle que deseja testar. Deixe os demais desligados.

| Controle | Como conectar | Como mudar de tela |
| --- | --- | --- |
| PS4 compatível | No primeiro pareamento, com o controle desligado e sem cabo, segure SHARE e PS juntos até a luz piscar rapidamente. Para reconectar, toque em PS. | Pressione OPTIONS para avançar de 1 a 7 e voltar a 1. |
| MOCUTE-032 | Coloque em GAME, segure START até o LED piscar e toque em X quando solicitado. | Com o controle conectado, dê um toque curto em START para alternar entre 1, 2 e 5. |
| TCQI | Passe a chave lateral para ON. Use o anel à esquerda e o botão avulso à direita. | Envie `1` ou `5` pelo Monitor Serial. |

Para ir direto a uma tela após a conexão, digite o número no Monitor Serial e pressione Enter. Para ver o relatório sem trocar de tela, envie `?`. **Copie o relatório antes de desligar o controle.** A próxima conexão inicia um diagnóstico novo.

## Bateria do PS4

Ao conectar o PS4, observe o canto superior direito do display. A bateria aparece nas sete telas. A classe estima a porcentagem a partir da faixa de carga informada pelo controle. Por exemplo, a faixa de 60% a 69% aparece como `65%`. O ícone fica vermelho quando a estimativa é de 15% ou menos.

Ao ligar o controle, conectar o cabo ou retirá-lo, a estimativa pode mudar rapidamente. Aguarde o valor se estabilizar. Para saber se o controle indicou o fim da recarga, procure `OK` ao lado da porcentagem.

| Indicação | Significado |
| --- | --- |
| `65%` | Exemplo de carga estimada. Sem símbolo ao lado, o controle informa que está sem cabo. |
| `+` | O controle informa que está carregando. Pode aparecer mesmo em 100% enquanto a recarga termina. |
| `OK` | O controle confirmou a carga completa. |
| `USB` | O controle detectou o cabo, mas não confirmou a recarga nem a carga completa. |
| `--` | Ainda não há uma leitura válida. A bateria pode ter carga mesmo assim. |

Para conferir a recarga, observe o nível sem cabo e depois conecte o cabo de alimentação ao PS4, mantendo a conexão Bluetooth. Aguarde alguns segundos e envie `?` no Monitor Serial. Na linha `BATTERY`, o valor `1` confirma a indicação de cada campo. Por exemplo, `cabo=1 carregando=1 completa=0` indica que a recarga está em andamento.

Se o controle detectar o cabo e não informar a carga, você pode ver `--` e `USB` juntos. Alguns controles compatíveis enviam um valor fixo ou omitem a informação. O MOCUTE-032 e o TCQI não exibem esse indicador.

**Método usado** · [`battery()`](../../../src/ES_Joystick/README.md#battery) · **Somente a porcentagem** · [`batteryLevel()`](../../../src/ES_Joystick/README.md#batterylevel)

[Voltar ao índice](#índice)

## Botões e setas

Pressione um comando por vez e solte. O amarelo indica que está ativo. A borda verde indica que a placa já recebeu esse comando. Um pulso curto pode passar direto para a borda verde entre duas atualizações da tela.

- **PS4** — Comece pelas quatro setas do direcional. Mover o analógico esquerdo sozinho não conta para esse teste. Confira X, círculo, quadrado, triângulo, L1, R1, L2 e R2. Clique nas alavancas para testar L3 e R3. Pressione o painel tátil até sentir o clique. Teste SHARE, dê um toque curto em PS e deixe OPTIONS por último.
- **MOCUTE-032** — Mova o direcional nos quatro sentidos. Teste X, A, iOS e triângulo. Passe para KEY e confira a identificação no topo. Volte a GAME e toque em START.
- **TCQI** — Toque em cima, baixo, esquerda e direita. Confira um toque em cada contador e a última seta exibida. Toque no centro do anel e depois no botão avulso. Ambos enviam Enter e somam no mesmo contador B1. Segurar uma tecla gera um pulso curto. Para repetir o comando, solte e pressione novamente.

OPTIONS e START também contam como botões e avançam para outra tela no mesmo toque. Envie `1` para voltar. O painel identifica os botões da carcaça mesmo se você tiver trocado B1 e B2 na calibração.

**Métodos usados** · [`updateBatch()`](../../../src/ES_Joystick/README.md#updatebatch) · [`input()`](../../../src/ES_Joystick/README.md#input) · [`rawAxes()`](../../../src/ES_Joystick/README.md#rawaxes) · [`calibration()`](../../../src/ES_Joystick/README.md#calibration)

[Voltar ao índice](#índice)

## Analógicos e gatilhos

No PS4, mova primeiro o analógico esquerdo e depois o direito. No MOCUTE, selecione GAME e mova a alavanca. Em KEY, a indicação `Sem analogico` é esperada.

1. Faça um círculo pela borda, solte e confira se o ponto volta ao centro. Os valores levam em conta a calibração em uso.
2. Mova apenas para a esquerda e a direita para observar X. Mova para cima e para baixo para observar Y. A escala vai de −512 a 511, com centro em zero. Esquerda e cima são negativas.
3. No PS4, aperte **L2** lentamente, pare na metade por alguns segundos e só depois pressione até o fim. Solte e repita com **R2**. Observe a barra e o número durante o movimento.

Cada gatilho tem uma leitura atual de 0 a 255 e um máximo alcançado. `ANA` indica que a biblioteca detectou valores intermediários. `?` significa que ainda falta confirmação. Se a leitura pular de 0 para 255, tente novamente bem devagar. Um pico de 255, sozinho, não comprova que você consegue dosar a pressão.

Para corrigir um desvio de centro ou ajustar o curso das alavancas, veja [Joystick-Calibration](../README.md#joystick-calibration).

**Métodos usados** · [`input()`](../../../src/ES_Joystick/README.md#input) · [`rawAxes()`](../../../src/ES_Joystick/README.md#rawaxes) · [`capability()`](../../../src/ES_Joystick/README.md#capability)

[Voltar ao índice](#índice)

## Touchpad e clique

A superfície do PS4 pode informar a posição de até dois dedos. O clique é um botão independente.

1. Deslize um dedo na horizontal e depois na vertical, sem pressionar. O ponto deve acompanhar o movimento e desaparecer quando você retirar o dedo.
2. Encoste dois dedos, um de cada vez. Aproxime-os e afaste-os. Confira os pontos azul e laranja e as duas linhas com coordenadas.
3. Retire apenas o primeiro dedo. O ponto restante deve manter a cor. Solte tudo e pressione o painel até sentir o clique. A moldura fica verde e `CLIQUE` acende.

No Monitor Serial, `TOUCH mask` indica quais posições estão ativas. `0` significa nenhum dedo, `1` apenas o primeiro, `2` apenas o segundo e `3` os dois. `click=1` indica o botão apertado. Se o clique funcionar sem que os pontos apareçam, consulte a [tela de sensores](#acelerômetro-e-giroscópio) e verifique também se chegam os dados de movimento.

**Métodos usados** · [`touch()`](../../../src/ES_Joystick/README.md#touch) · [`pressed()`](../../../src/ES_Joystick/README.md#pressed) · [`requestExtendedReport()`](../../../src/ES_Joystick/README.md#requestextendedreport)

[Voltar ao índice](#índice)

## Saídas

**Desconecte os fones do PS4 antes de testar o alto-falante.** Use um comando por vez.

| Botão | O que conferir no controle |
| --- | --- |
| X | A barra passa por vermelho, verde e azul a cada toque. |
| L1 | Apenas o motor esquerdo vibra por 360 ms. |
| R1 | Apenas o motor direito vibra por 360 ms. |
| Triângulo | O alto-falante emite um bipe de 1.000 Hz por 200 ms. |
| Círculo | Interrompe o som e a vibração, restaura a cor automática e cancela a pergunta atual. |

Quando aparecer `Funcionou?`, confirme **antes de passar para outra saída**. Use **↑** para sim ou **↓** para não. No Monitor Serial, `y` e `n` têm o mesmo efeito. Você pode repetir um teste para corrigir sua resposta.

Se aparecer `recusado` no Monitor Serial, a biblioteca não aceitou o comando e a tela não pede confirmação. Confira a conexão e a configuração da biblioteca. Ao sair desta tela, o programa interrompe as saídas de teste e restaura a cor automática.

**Métodos usados** · [`setRGB()`](../../../src/ES_Joystick/README.md#setrgb) · [`vibrate()`](../../../src/ES_Joystick/README.md#vibrate) · [`tone()`](../../../src/ES_Joystick/README.md#tone) · [`setCapability()`](../../../src/ES_Joystick/README.md#setcapability) · [`autoRGB()`](../../../src/ES_Joystick/README.md#autorgb)

[Voltar ao índice](#índice)

## Resumo e relatório

Ao abrir a tela 5, o programa também envia o relatório ao Monitor Serial. Você pode voltar às outras telas para completar um teste e enviar `?` para ler o resultado atualizado.

| O que aparece | Como interpretar |
| --- | --- |
| `Botoes` e `Setas` | Quantos comandos diferentes apareceram. No PS4, `14/14` indica que cada botão foi usado ao menos uma vez. No MOCUTE são cinco e no TCQI, um. As quatro setas são contadas à parte. |
| `B1` | Nos Minis, total de acionamentos do botão principal. |
| `Toques` e `Clique` | Maior número de dedos simultâneos e registro do clique físico no PS4. |
| `A` e `G` | As letras X, Y e Z indicam os eixos em que houve variação suficiente no acelerômetro e no giroscópio. Um traço indica que o limite ainda não foi atingido. |
| `MIC` | Sua resposta ao teste de voz. `?` indica ausência de confirmação. |
| `OK`, `FALHA` e `Pendente` | Resultado que você informou para cada saída ou indicação de que falta uma resposta. |

No PS4, a linha [`BATTERY`](#bateria-do-ps4) do relatório mostra a estimativa, o cabo e o estado da recarga. Por exemplo, `BATTERY 100% cabo=1 carregando=1 completa=0` indica recarga em andamento. Quando o controle confirma a carga completa, a linha passa a `BATTERY 100% cabo=1 carregando=0 completa=1`.

No relatório, `D-pad U/D/L/R` traz as contagens de cima, baixo, esquerda e direita. A linha `presses` lista B1, B2, B3, B4, START, L1, R1, L2, R2, SHARE, L3, R3, PS e clique do touchpad, nessa ordem. START corresponde a OPTIONS no PS4. As posições sem botão no controle ficam em zero.

Para conferir um possível toque duplo, anote o contador, aperte o botão apenas uma vez, solte e envie `?` de novo. Compare os dois valores. Um resumo completo confirma que os comandos chegaram. Para avaliar precisão, observe também as leituras durante o movimento.

**Métodos usados** · [`packets()`](../../../src/ES_Joystick/README.md#packets) · [`queuePeak()`](../../../src/ES_Joystick/README.md#queuepeak) · [`dropped()`](../../../src/ES_Joystick/README.md#dropped)

[Voltar ao índice](#índice)

## Acelerômetro e giroscópio

Apoie o PS4 em uma superfície plana e pressione **X** para reiniciar o registro dos valores mínimos e máximos dos sensores. Depois, segure o controle com as duas mãos.

1. Incline para a esquerda, para a direita, para a frente e para trás. Observe a coluna de aceleração. A gravidade influencia os valores mesmo com o controle parado.
2. Gire como um volante e pare. Depois gire nos outros dois eixos. As barras de giro devem se mover e voltar para perto do centro quando o giro parar.
3. Envie `?` e veja os intervalos de `AX`, `AY`, `AZ`, `GX`, `GY` e `GZ` na linha `MOTION`.

Um eixo fica verde quando a diferença entre o maior e o menor valor alcança 1.024 unidades brutas. A cor ajuda a identificar movimento. Os números dependem do sensor e não representam graus ou uma medição de precisão.

Se aparecer `Aguardando sensores`, aguarde alguns segundos. O exemplo solicita os dados completos do PS4 quando faltam as leituras de movimento. Algumas versões do controle podem fornecer somente parte desses dados.

**Métodos usados** · [`motion()`](../../../src/ES_Joystick/README.md#motion) · [`requestExtendedReport()`](../../../src/ES_Joystick/README.md#requestextendedreport)

[Voltar ao índice](#índice)

## Microfone do headset

Conecte um **fone com microfone** à entrada do PS4. Aguarde `Fone com microfone`. Se aparecer `Fone sem mic detectado`, confira o encaixe do plugue e se o acessório tem microfone.

1. Dê um toque em **X** para iniciar a medição de 15 segundos. Conectar o fone sozinho não inicia o teste.
2. Faça silêncio por três segundos, fale perto do microfone por sete segundos e volte ao silêncio nos cinco segundos finais.
3. Observe a barra de nível e o pico. A escala é relativa, de 0 a 100. Confira se o nível sobe quando você fala e diminui nas pausas.
4. Ao final, use **↑** ou `y` para confirmar a resposta à voz. Use **↓** ou `n` se a barra não acompanhou a fala.

O exemplo não grava a voz. **Círculo** cancela a medição. Sair da tela ou desconectar o headset também interrompe o teste. Se aparecer `Sem dados do microfone`, a placa não recebeu amostras de áudio. Isso difere de receber amostras com nível baixo durante o silêncio.

**Métodos usados** · [`startMicrophoneTest()`](../../../src/ES_Joystick/README.md#startmicrophonetest) · [`microphone()`](../../../src/ES_Joystick/README.md#microphone) · [`stopMicrophoneTest()`](../../../src/ES_Joystick/README.md#stopmicrophonetest)

[Voltar ao índice](#índice) · [Todos os exemplos](../README.md)
