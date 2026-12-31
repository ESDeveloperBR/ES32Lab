| [Documentação da classe ES_Joystick](README.md) · [Exemplos](../../examples/Joystick/README.md) |
| :---: |

---

# Histórico de versões

## 0.26.0

- Consulte a [carga estimada do PS4](README.md#batterylevel) e veja se o controle informa [cabo conectado, recarga ou carga completa](README.md#battery).
- O [Joystick-Diagnostics](../../examples/Joystick/Joystick-Diagnostics/README.md#bateria-do-ps4) exibe a bateria nas sete telas do PS4 e no relatório do Monitor Serial. Quando não há leitura, o painel mostra `--`.

## 0.25.0

- Consulte os [controles cadastrados](README.md#pairing) na ES32Lab, inclusive os que estão desligados. O novo [`pairingId()`](README.md#pairingid) identifica também o TCQI. O comportamento de [`deviceId()`](README.md#deviceid) foi preservado.
- Para impedir o uso de um controle nesta placa, use [`block()`](README.md#block). Para voltar a permiti-lo, use [`unblock()`](README.md#unblock). O bloqueio continua após reiniciar a placa.
- [`forget()`](README.md#forget) remove o pareamento de um controle. [`forgetAll()`](README.md#forgetall) remove os pareamentos dos controles cadastrados na classe. Ambas preservam as calibrações e os bloqueios.
- No exemplo [Joystick-PairingManager](../../examples/Joystick/README.md#joystick-pairingmanager), o display mostra até três entradas, a marca `>` do controle selecionado e a contagem de B1. O Monitor Serial oferece a lista completa e pede confirmação antes de esquecer um ou todos.

## 0.24.0

- No ESP32 original, a biblioteca seleciona automaticamente o tratamento de Bluetooth do Arduino-ESP32 2.x ou 3.x. As versões de referência são **2.0.17** e **3.3.12** do pacote de placas **esp32**. A versão do pacote de placas é independente da versão da Arduino IDE.
- Use os mesmos métodos [`begin()`](README.md#begin), [`update()`](README.md#update) e [`updateBatch()`](README.md#updatebatch) nos dois ambientes. Para acompanhar a conexão, abra o [exemplo pelo Monitor Serial](../../examples/Joystick/README.md#joystick-serialmonitor) ou o [painel universal](dashboards/README.md).
- Se a fila Bluetooth estiver cheia, a biblioteca tenta novamente as operações pendentes de conexão e desconexão nas próximas leituras. Mantenha a leitura do controle no `loop()`.

## 0.23.0

- [`panel.begin()`](dashboards/README.md#begin) agora desmarca o cartão microSD antes de iniciar o display. No [exemplo do painel universal](../../examples/Joystick/README.md#joystick-universalpanel), basta chamar esse método para preparar a tela. Quem já usa o painel pode retirar do `setup()` as duas linhas que configuravam `CS_SD` para essa tarefa.
- O [Joystick-Diagnostics](../../examples/Joystick/Joystick-Diagnostics/README.md) tem sete telas. Nas duas novas telas você pode observar o [acelerômetro e o giroscópio](README.md#motion) e medir a [atividade do microfone do headset](README.md#microphone) no PS4.
- O método [`requestExtendedReport()`](README.md#requestextendedreport) permite solicitar dados adicionais quando o controle envia apenas os comandos básicos.
- O [guia da classe](README.md#índice) indica os controles compatíveis com cada método e traz exemplos de uso. Consulte também o [catálogo de controles](docs/README.md) e o [guia dos painéis](dashboards/README.md).
- Para acessar as sete telas do PS4, use a biblioteca e o exemplo de diagnóstico da versão 0.23.0 juntos. Na versão 0.22.0, o diagnóstico termina na tela 5.

## 0.22.0

- [`touch()`](README.md#touch) acompanha até dois contatos no PS4. O clique físico continua disponível em [`pressed(ES_Joystick::TOUCHPAD)`](README.md#pressed).
- O diagnóstico reúne botões, analógicos, gatilhos, painel tátil, saídas e resumo em cinco telas.
- O envio de [bipes](README.md#tone) passa a considerar a ocupação do canal Bluetooth.

## 0.21.0

A [calibração por controle](README.md#calibração-dos-analógicos-e-botões) permite corrigir o centro e o alcance, ajustar a zona morta e remapear quatro botões. Você decide quando salvar. [`capability()`](README.md#capability) ajuda a distinguir recursos confirmados, pendentes ou indisponíveis.

## 0.20.0

O programa pode [pausar ou retomar a busca de controles](README.md#busca-de-controles-e-wi-fi) e escolher entre o modo normal e o econômico durante o uso do Wi-Fi.

## 0.19.1

O [alto-falante do PS4](README.md#som-no-alto-falante) permite emitir e interromper bipes enquanto a aplicação continua recebendo comandos.

## 0.19.0

O programa pode [acionar os dois motores](README.md#vibração) de forma independente e mudar a [cor da barra](README.md#cores-e-barra-de-luz) durante a vibração.

## 0.18.0

A [leitura em lote](README.md#updatebatch) permite tratar vários toques entre duas atualizações do display. Os [indicadores da fila](README.md#diagnóstico-da-fila-de-entrada) ajudam a acompanhar a velocidade da leitura.

## 0.17.0

A classe identifica [MOCUTE-032, TCQI e controles compatíveis com PS4](docs/README.md). Os três modelos compartilham comandos de direção e ação. O [painel universal](dashboards/README.md) mostra o modelo conectado e os comandos recebidos.
