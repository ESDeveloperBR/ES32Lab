| [Índice da classe ES_Joystick](../README.md#índice) · [Exemplos](../../../examples/Joystick/README.md) · [Banco de imagens](../docs/images/README.md) |
| :---: |

---

# Painéis da ES_Joystick

Use [`UniversalPanel`](UniversalPanel.h) para acompanhar um controle na tela de 160 × 128 pixels da ES32Lab. O painel mostra **o modelo, a conexão, as setas, os botões e um contador de acionamentos de B1**. A [`ES_Joystick`](../README.md) identifica o controle. Sua aplicação fornece o valor do contador e pode manter a contagem ao trocar de modelo.

| MOCUTE-032 · GAME | Compatível com PS4 | TCQI · BLE |
| :---: | :---: | :---: |
| ![MOCUTE com esquerda e X destacados e B1 em 1](../docs/images/panel-mocute.webp) | ![PS4 com cima, direita e X destacados e B1 em 2](../docs/images/panel-ps4.webp) | ![TCQI com Enter destacado e B1 em 3](../docs/images/panel-tcqi.webp) |
| Esquerda e X | Diagonal e X | Enter |

As prévias mostram **o mesmo painel em três momentos**. Toque em X no MOCUTE, troque para o PS4 e pressione X. Depois, conecte o TCQI e acione Enter. Sem reiniciar a placa, o contador passa de `B1 x 1` para `B1 x 2` e chega a `B1 x 3`.

## Índice

1. [Qual painel escolher](#qual-painel-escolher)
2. [Executar o exemplo completo](#executar-o-exemplo-completo)
3. [Ler os elementos da tela](#ler-os-elementos-da-tela)
4. [Incluir o painel em outro projeto](#incluir-o-painel-em-outro-projeto)
   - [Como o painel prepara o display](#como-o-painel-prepara-o-display)
5. [Métodos do painel](#métodos-do-painel)
   - [Construtor `UniversalPanel()`](#construtor)
   - [`begin()`](#begin)
   - [`update()`](#update)
   - [Como combinar os comandos](#máscaras-de-entrada)
6. [Exibir toques curtos e contar acionamentos](#exibir-toques-curtos-e-contar-acionamentos)
7. [Diagnóstico](#diagnóstico)
8. [Dúvidas frequentes](#dúvidas-frequentes)

---

## Qual painel escolher

| Quero… | Exemplo | Onde aparece o resultado |
| --- | --- | --- |
| Exibir as entradas e contar acionamentos de B1 | [Joystick-UniversalPanel](../../../examples/Joystick/Joystick-UniversalPanel/Joystick-UniversalPanel.ino) | Painel reutilizável no display |
| Testar os recursos de um controle | [Joystick-Diagnostics](../../../examples/Joystick/Joystick-Diagnostics/README.md) | Até sete telas e um relatório no Monitor Serial |
| Comparar a barra de luz e os dois motores | [Joystick-PS4Outputs](../../../examples/Joystick/Joystick-PS4Outputs/Joystick-PS4Outputs.ino) | Cor solicitada e intensidade de cada motor no display |
| Testar bipes no alto-falante do controle | [Joystick-PS4Tone](../../../examples/Joystick/Joystick-PS4Tone/Joystick-PS4Tone.ino) | Frequência e duração no display, som no controle |
| Acompanhar até quatro controles | [Joystick-MultiPlayer](../../../examples/Joystick/README.md#joystick-multiplayer) | Contadores separados no Monitor Serial, um por posição configurada |

Para [usar o painel universal em outra aplicação](#incluir-o-painel-em-outro-projeto), inclua `<UniversalPanel.h>`. Os exemplos de som e vibração desenham suas próprias telas dentro dos arquivos `.ino`. O [diagnóstico](#diagnóstico) usa dois arquivos auxiliares na pasta do exemplo.

## Executar o exemplo completo

Você precisa de uma ES32Lab, um cabo USB de dados e um controle. O programa desenha os símbolos diretamente no display colorido da placa, também chamado de TFT. Pode deixar o leitor de cartão microSD vazio.

1. Na Arduino IDE, abra **Arquivo → Exemplos → ES32Lab → Joystick → Joystick-UniversalPanel** ou abra o [arquivo do exemplo](../../../examples/Joystick/Joystick-UniversalPanel/Joystick-UniversalPanel.ino).
2. Selecione a placa e a porta da ES32Lab. Clique em **Carregar** e aguarde **Procurando...** no display.
3. Ligue um controle conforme a tabela. Ao aparecer **Conectado**, experimente o comando indicado.
4. Para trocar, desligue o controle atual. Espere o painel voltar a procurar e ligue o próximo. Deixe a ES32Lab ligada para conservar a contagem.

| Controle | Como conectar | O que experimentar |
| --- | --- | --- |
| [MOCUTE-032](../docs/README.md#mocute-032) | Coloque a chave em GAME e segure START até o LED piscar. | Mova para a esquerda e aperte X. Se aparecer “Toque X no Mini”, esse primeiro toque já pode entrar na contagem. |
| [Compatível com PS4](../docs/README.md#ps4) | Com o controle desligado e sem cabo, segure SHARE e PS até a luz piscar rápido. Para reconectar, toque só em PS. | Segure cima e direita ao mesmo tempo e aperte X. Confira as duas setas acesas e o novo total de B1. |
| [TCQI](../docs/README.md#tcqi) | Passe a chave para ON e segure o controle com o anel à esquerda. | Toque no botão avulso ou no centro do anel. Ambos emitem Enter. Um toque em cada um, em sequência, soma dois acionamentos. |

Para conferir os valores no computador, abra o **Monitor Serial** em **115200**. Envie `?` para ver o resumo ou aguarde cinco segundos. O exemplo funciona também com o monitor fechado.

[Voltar ao índice](#índice)

## Ler os elementos da tela

| Região | O que observar |
| --- | --- |
| Cabeçalho | J1 é a indicação fixa da primeira posição. O nome passa de “Universal” para o [controle identificado](../README.md#name). |
| Canto superior direito | `#01`, `#02` e outros números representam o [cadastro local](../README.md#deviceid) na placa. `BLE` identifica o Bluetooth de baixa energia do TCQI. |
| Estado da conexão | Acompanhe a [busca e a conexão](../README.md#status). No MOCUTE, `?` indica que o modo ainda está indefinido. Mova o direcional para [confirmar GAME ou KEY](../README.md#modeconfirmed). |
| Setas à esquerda | Mostram a direção. Duas setas juntas representam uma diagonal. Para ver o deslocamento das alavancas, use a tela 2 do [diagnóstico](#diagnóstico). |
| Círculo à direita | Mostra B1, identificado como X no MOCUTE e no PS4 ou ENTER no TCQI. O destaque amarelo representa um comando ativo ou recente. |
| Contador de acionamentos | `B1 x 3` significa que a aplicação contou três toques. O exemplo recomeça em zero quando a ES32Lab reinicia. |
| Rodapé | Mostra B2, B3, B4 e START. No PS4, START corresponde a OPTIONS. No TCQI, esses quatro campos ficam apagados. |

As legendas correspondem ao [mapeamento padrão](../docs/README.md#mapa-de-comandos). Se você trocar B1 com B2 na [calibração](../../../examples/Joystick/README.md#joystick-calibration), o contador seguirá a nova função de B1 e a legenda do painel continuará a mesma.

## Incluir o painel em outro projeto

Crie um novo sketch na Arduino IDE e copie o código completo abaixo. O [arquivo público](../../UniversalPanel.h) já inclui a [implementação do painel](UniversalPanel.h).

```cpp
#include <Arduino.h>
#include <ES32Lab.h>        // Board, display and controller | Placa, display e controle
#include <UniversalPanel.h> // Reusable panel | Painel reutilizável

ES_Joystick joystick;      // Detect the controller | Identifica o controle
UniversalPanel panel;      // Keep the display state | Mantém o estado da tela
unsigned total = 0;        // B1 press count | Contador de acionamentos de B1

void setup() {
    panel.begin();             // Draw the initial screen | Desenha a tela inicial
    joystick.begin();          // Start Bluetooth | Inicia o Bluetooth
}

void loop() {
    joystick.update();         // Read the controller | Lê o controle
    if (joystick.connected() && joystick.justPressed(ES_Joystick::BUTTON1)) {
        ++total;               // Count each press once | Conta cada acionamento uma vez
    }

    // Show the inputs and the count | Exibe os comandos e a contagem
    const auto& state = joystick.input();
    panel.update(joystick, state.directions, state.buttons, total);
}
```

**Resultado esperado.** Pressione B1 e mantenha-o apertado. O contador sobe uma vez. Para contar outro acionamento, solte e toque de novo. No TCQI, o destaque pode passar depressa. O [exemplo completo](#exibir-toques-curtos-e-contar-acionamentos) prolonga o destaque na tela para facilitar a leitura.

### Como o painel prepara o display

Para usar o display, basta chamar **`panel.begin()`** no `setup()`. O painel cuida da seleção dos dispositivos na ES32Lab. Você pode deixar o leitor de microSD vazio.

| Linha em `setup()` | O que acontece |
| --- | --- |
| [`panel.begin();`](#begin) | O painel desmarca o cartão, inicializa o display, ajusta a orientação e desenha a primeira tela. |
| [`joystick.begin();`](../README.md#begin) | A classe `ES_Joystick` inicia a comunicação Bluetooth e a busca pelo controle. |

O display e o leitor de microSD compartilham fios de comunicação. Esse conjunto de fios forma o **barramento SPI**. Cada dispositivo tem seu próprio pino de seleção, chamado de **CS** (*Chip Select*). O pino do cartão é `CS_SD`, que corresponde ao GPIO 5 na ES32Lab usada neste guia.

O cartão responde quando esse pino está em nível baixo. Por isso, antes de inicializar o display, `panel.begin()` configura o pino como saída e o coloca em nível alto. **O cartão fica desmarcado**, sem responder aos comandos enviados à tela. Ele continua alimentado e pode ser usado mais tarde.

O painel não inicializa o microSD nem lê ou grava arquivos. A classe `ES_Joystick` também não possui métodos para acessar o cartão. Se você usar apenas o Monitor Serial, pode dispensar o painel e manter a leitura do controle, como no [exemplo de leitura pela serial](../../../examples/Joystick/README.md#joystick-serialmonitor).

[Voltar ao índice](#índice)

## Métodos do painel

A classe `UniversalPanel` cuida do display. A classe `ES_Joystick` lê o controle. Use o [construtor](#construtor) para declarar o painel, [`begin()`](#begin) no `setup()` para desenhar a tela inicial e [`update()`](#update) no `loop()` para mostrar cada mudança.

### Construtor

`UniversalPanel()` cria o objeto que guarda o último estado desenhado na tela. Assim, a próxima atualização pode identificar quais campos mudaram.

#### Compatibilidade

**MOCUTE-032, TCQI e PS4.** Use a mesma declaração para os três modelos. O controle pode estar desligado nesse momento.

#### Sintaxe

```cpp
UniversalPanel();
```

#### Parâmetros

Nenhum. O construtor usa o display da ES32Lab e dispensa a indicação do modelo do controle.

#### Retorno

O construtor cria o objeto e não tem tipo de retorno.

#### Exemplo

Declare os dois objetos antes de `setup()` para que continuem disponíveis a cada passagem pelo `loop()`.

```cpp
ES_Joystick joystick; // Read Bluetooth input | Lê os comandos Bluetooth
UniversalPanel panel; // Remember the last screen | Guarda o estado da última tela
```

#### Observações

Use `UniversalPanel panel;`, sem parênteses depois de `panel`. Essa é a forma de criar o objeto em C++. Deixe a inicialização do display para o `setup()`.

**Veja também** · [Construtor de ES_Joystick](../README.md#construtor) · [`panel.begin()`](#begin) · [Exemplo completo](#incluir-o-painel-em-outro-projeto)

[Voltar ao índice](#índice)

---

### `begin()`

Desmarca o cartão microSD automaticamente e inicializa o display na rotação 3. Desenha o cabeçalho com J1, as setas e os botões e exibe `B1 x 0`. A mensagem inicial é `Iniciando...`.

#### Compatibilidade

**MOCUTE-032, TCQI e PS4.** A tela inicial é igual para os três modelos. O nome e os comandos disponíveis aparecem quando [`panel.update()`](#update) recebe os dados do controle conectado.

#### Sintaxe

```cpp
void begin();
```

#### Parâmetros

Nenhum. O próprio painel define a orientação, as cores e a posição dos elementos.

#### Retorno

`void`. O método desenha a tela e não devolve um valor. Para conferir a conexão Bluetooth, consulte [`joystick.connected()`](../README.md#connected).

#### Exemplo

Dentro de `setup()`, inicie o painel e depois a busca pelo controle.

```cpp
panel.begin();    // Initialize the TFT | Inicializa o display
joystick.begin(); // Start controller discovery | Inicia a busca pelo controle
```

#### Observações

Chame `panel.begin()` uma vez no início. Repetir essa chamada no `loop()` limpa a tela a cada leitura. Se outra tela ocupar o display, chame `panel.begin()` ao retornar ao painel e passe o total atual na próxima chamada de `panel.update()`. A variável `total` pertence à aplicação e conserva seu valor durante essa troca.

**Veja também** · [Como o painel prepara o display](#como-o-painel-prepara-o-display) · [`joystick.begin()`](../README.md#begin) · [`panel.update()`](#update)

[Voltar ao índice](#índice)

---

### `update()`

Mostra o estado da conexão, as entradas fornecidas e o contador. O painel redesenha apenas os campos que mudaram desde a chamada anterior.

#### Compatibilidade

| Controle | Direções | Botões exibidos com a configuração padrão |
| --- | --- | --- |
| MOCUTE-032 | Alavanca em GAME ou setas digitais em KEY. O modo aparece ao lado da conexão. | B1 = X, B2 = A, B3 = iOS, B4 = triângulo e START. |
| TCQI | Pulsos das quatro setas do anel. | B1 = Enter, tanto no centro quanto no botão avulso. Os outros campos ficam apagados. |
| PS4 | Direcional ou analógico esquerdo. Duas setas destacadas indicam uma diagonal. | B1 = X, B2 = círculo, B3 = quadrado, B4 = triângulo e START = OPTIONS. |

#### Sintaxe

```cpp
void update(const ES_Joystick& joystick, uint8_t directions,
            uint16_t buttons, unsigned total);
```

#### Parâmetros

Os quatro argumentos são obrigatórios, na ordem abaixo.

| Parâmetro | Tipo | O que informar |
| --- | --- | --- |
| `joystick` | `const ES_Joystick&` | O mesmo objeto usado para ler o controle. O painel consulta conexão, nome, modo e cadastro sem alterar o objeto. |
| `directions` | `uint8_t` | Passe `joystick.input().directions`. Os quatro primeiros bits selecionam as setas. Use `0` para apagar os destaques. |
| `buttons` | `uint16_t` | Passe `joystick.input().buttons`. O painel considera B1 a B4 e START. No TCQI, considera somente B1. Use `0` para apagar os destaques. |
| `total` | `unsigned` | O número de acionamentos que a aplicação contou. Use `0` para mostrar zero. |

#### Retorno

`void`. O método atualiza o display e não devolve um valor.

#### Exemplo

No `loop()`, leia o controle, conte o novo acionamento de B1 e atualize a tela.

```cpp
joystick.update(); // Read the controller first | Lê primeiro o controle
if (joystick.connected() && joystick.justPressed(ES_Joystick::BUTTON1)) {
    ++total;       // Count once per press | Conta uma vez por acionamento
}
const auto& state = joystick.input(); // Get the current input | Consulta os comandos atuais
panel.update(joystick, state.directions, state.buttons, total); // Refresh the panel | Atualiza o painel
```

#### Observações

A chamada `panel.update()` usa os dados já lidos pela aplicação. Continue chamando [`joystick.update()`](../README.md#update) ou [`joystick.updateBatch()`](../README.md#updatebatch) antes de desenhar, inclusive durante a busca. Se o controle desconectar, o painel apaga os destaques e continua mostrando o `total` informado. Para reiniciar a contagem, atribua `0` à variável `total` antes de atualizar a tela.

**Veja também** · [`input()`](../README.md#input) · [`justPressed()`](../README.md#justpressed) · [Máscaras de entrada](#máscaras-de-entrada) · [Toques curtos](#exibir-toques-curtos-e-contar-acionamentos)

[Voltar ao índice](#índice)

### Máscaras de entrada

Os campos `directions` e `buttons` de [`input()`](../README.md#input) reúnem vários comandos em um só número por grupo. Cada comando ocupa um bit. Na maioria das aplicações, passe os campos diretamente, como no exemplo acima.

| Campo | Valores que o painel exibe |
| --- | --- |
| `directions` | `UP = 1`, `DOWN = 2`, `LEFT = 4`, `RIGHT = 8` |
| `buttons` | `BUTTON1 = 1`, `BUTTON2 = 2`, `BUTTON3 = 4`, `BUTTON4 = 8`, `START = 16` |

Para mostrar uma diagonal, combine duas direções com o operador `|`. Por exemplo, `ES_Joystick::UP | ES_Joystick::RIGHT` vale 9. Ao pressionar essa diagonal junto com B1, o painel recebe 9 em `directions` e 1 em `buttons`.

[Voltar ao índice](#índice)

## Exibir toques curtos e contar acionamentos

O TCQI envia um pulso e volta ao repouso, mesmo se você mantiver a seta pressionada. Para que um toque rápido fique visível, o [Joystick-UniversalPanel](../../../examples/Joystick/Joystick-UniversalPanel/Joystick-UniversalPanel.ino) separa a leitura do controle do desenho da tela.

1. [`updateBatch(12, processReport)`](../README.md#updatebatch) lê até 12 pacotes por passagem. A função `processReport()` recebe os relatórios válidos na ordem de chegada.
2. Quando o estado muda, `handleInput()` usa [`justPressed(BUTTON1)`](../README.md#justpressed) para contar cada acionamento de B1 uma única vez e guarda os destaques em `shownDirections` e `shownButtons`.
3. A classe [`ES_TimeInterval`](../../ES_TimeInterval/README.md) mantém pelo menos 20 ms entre atualizações da tela. Os destaques de toques curtos ficam visíveis por cerca de 270 ms. Uma troca de controle ou modo limpa os destaques anteriores.

Para comandar sua aplicação, consulte `joystick.input()`. Reserve `shownDirections` e `shownButtons` para o desenho. Assim, a aplicação reconhece a soltura mesmo enquanto a seta continua amarela no display.

[Voltar ao índice](#índice)

## Diagnóstico

Abra o [guia do Joystick-Diagnostics](../../../examples/Joystick/Joystick-Diagnostics/README.md) para conferir uma função de cada vez. O PS4 usa **OPTIONS** para passar pelas sete telas. O MOCUTE usa **START** para alternar entre 1, 2 e 5. No TCQI, selecione 1 ou 5 pelo Monitor Serial.

| Tela | O que conferir |
| --- | --- |
| 1 · Botões | Setas e botões recebidos, com contadores de pulsos no TCQI. |
| 2 · Eixos | Posição das alavancas em GAME no MOCUTE e dos dois analógicos e gatilhos no PS4. |
| 3 · Toque | Até dois dedos e o clique físico do [touchpad](../README.md#touch) em testes separados. |
| 4 · Saídas | X para a [cor](../README.md#setrgb), L1 e R1 para os [motores](../README.md#vibrate) e triângulo para o [bipe](../README.md#tone). Confirme cada resultado com cima ou baixo. |
| 5 · Resumo | Comandos já recebidos e avaliações do usuário. Envie `?` antes de desligar para consultar o relatório. |
| 6 · Sensores | Inclinação e rotação nos três eixos do [acelerômetro e giroscópio](../README.md#motion). |
| 7 · Microfone | Conecte um fone com microfone ao PS4 e pressione X. O [medidor](../README.md#microphone) acompanha a voz por 15 segundos sem gravá-la. |

**Para adaptar essas telas**, abra a pasta do [exemplo](../../../examples/Joystick/Joystick-Diagnostics/Joystick-Diagnostics.ino) inteira. O arquivo [DiagnosticState.h](../../../examples/Joystick/Joystick-Diagnostics/DiagnosticState.h) reúne as leituras e os contadores. O [DiagnosticPanel.h](../../../examples/Joystick/Joystick-Diagnostics/DiagnosticPanel.h) desenha o estado fornecido. O programa chama `test.record(pad)` a cada relatório e `panel.draw(joystick, test)` a cada 40 ms. A seleção de telas, os testes de saída e o início e fim da medição de voz ficam no `.ino`.

[Voltar ao índice](#índice)

## Dúvidas frequentes

| Observação | Como proceder |
| --- | --- |
| Vejo as mensagens no Monitor Serial e a tela não muda. | Confirme que abriu o exemplo com painel. No seu sketch, chame [`panel.begin()`](#begin) no `setup()` e [`panel.update()`](#update) depois da leitura do controle no `loop()`. |
| A tela pisca ou o contador volta a zero a cada leitura. | Deixe `panel.begin()` no `setup()` e declare `total` fora do `loop()`. |
| O painel continua em “Procurando...”. | Confira se o controle está ligado e desconectado de outros aparelhos. Continue chamando a leitura do joystick no `loop()`. |
| O contador aumenta, mas o destaque some depressa. | Use o [exemplo com temporizadores](#exibir-toques-curtos-e-contar-acionamentos) para deixar os pulsos visíveis. |
| J1 aparece amarelo e a barra do PS4 fica branca. | O amarelo de J1 é fixo no painel universal. Confira a resposta física da barra com [Joystick-PlayerColor](../../../examples/Joystick/Joystick-PlayerColor/Joystick-PlayerColor.ino). |
| Posso usar dois painéis universais ao mesmo tempo? | Cada instância ocupa o display inteiro e desenha a mesma marca J1. Para acompanhar vários controles, abra o [exemplo com até quatro posições](../../../examples/Joystick/README.md#joystick-multiplayer) pelo Monitor Serial. |

---

| [Voltar ao índice](#índice) · [Documentação da classe](../README.md#índice) · [Exemplos](../../../examples/Joystick/README.md) |
| :---: |
