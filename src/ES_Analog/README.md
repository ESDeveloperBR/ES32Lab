| [Índice de classes contidas na LIB ES32Lab](../../README.md#classes-disponíveis) |
| :------: |

---

# Documentação da Classe ES_Analog

A `ES_Analog` lê sinais analógicos lentos no ADC1 do **ESP32 clássico**. Comece girando o potenciômetro POT1 e acompanhando os números no Monitor Serial. A classe reúne várias amostras do pino em uma única leitura. Esse conjunto de amostras é um **lote**.

| Quero obter | Método | Resultado |
|---|---|---|
| A posição do potenciômetro em contagens | [`sensor.read()`](#metodo-read) | Um número de 0 a 4095 |
| A tensão no pino | [`sensor.readMilliVolts()`](#metodo-milivolts) | Uma estimativa em milivolts (mV) |
| A contagem, a tensão e os avisos do mesmo lote | [`sensor.readDetails()`](#metodo-detalhes) | Um objeto `ES_Analog::Reading` |

**Cada chamada inicia uma nova leitura.** Para ver a contagem e a tensão das mesmas amostras, chame `readDetails()` uma vez. Os atalhos `read()` e `readMilliVolts()` devolvem `ES_Analog::INVALID` (65535) quando o respectivo resultado está indisponível.

## Índice

1. [Como incluir a classe](#como-incluir-a-classe)
2. [Primeira leitura](#primeira-leitura)
3. [Construtor e configuração](#construtor-e-configuração)
    - [`ES_Analog(pin)`](#metodo-construtor)
    - [`begin()`](#metodo-begin)
    - [`usesFactoryCalibration()`](#metodo-origem)
4. [Leitura imediata](#leitura-imediata)
    - [`read()`](#metodo-read)
    - [`readMilliVolts()`](#metodo-milivolts)
    - [`readDetails()`](#metodo-detalhes)
5. [Interpretação do resultado](#interpretação-do-resultado)
    - [`ES_Analog::Reading`](#es_analogreading)
    - [`Reading::valid()`](#metodo-valid)
    - [`Reading::inRange()`](#metodo-inrange)
    - [Avisos em `flags`](#avisos-em-flags)
6. [Leitura espaçada](#leitura-espaçada)
    - [`poll(batch, out)`](#metodo-poll)
    - [`Batch::reset()`](#metodo-reset)
7. [Calibração por canal](#calibração-por-canal)
    - [`ES_Analog::Point`](#es_analogpoint)
    - [`capturePoint(referenceMv, out)`](#metodo-captura)
    - [`setCalibration(low, high)`](#metodo-calibracao-dois-pontos) · reta de dois pontos
    - [`setCalibration(points, count)`](#metodo-calibracao-tabela) · tabela de 2 a 255 pontos
    - [`hasCalibration()`](#metodo-ajuste-ativo)
    - [`clearCalibration()`](#metodo-remover-ajuste)
    - [Como validar e reutilizar o ajuste](#como-validar-e-reutilizar-o-ajuste)
8. [Limites de uso](#limites-de-uso)
9. [Exemplos](#exemplos)

## Como incluir a classe

Use a **ES32Lab 0.17.0** ou mais recente e instale a dependência `TFT_eSPI_ES32Lab`, mesmo que use apenas o Monitor Serial. Confira o [guia de instalação](../../README.md#instalação).

Na Arduino IDE, abra **Arquivo → Exemplos → ES32Lab → Analog → Analog-Basic**. No VS Code com PlatformIO, copie o conteúdo do exemplo para `src/main.cpp` do projeto Arduino.

O cabeçalho `ES32Lab.h` já inclui a classe `ES_Analog`. Comece pelo exemplo [Analog-Basic](../../examples/Analog/Analog-Basic/Analog-Basic.ino) ou copie o programa da [primeira leitura](#primeira-leitura).

[Voltar ao índice](#índice)

---

## Primeira leitura

**Antes de começar, mantenha o ADC em 12 bits.** Esse é o formato esperado pela classe. Confira se outra parte do programa altera a resolução.

Com a ES32Lab desligada e sem câmera, coloque o jumper azul **POT1/P36/LDR** entre **POT1** e **P36**. Deixe P36 sem outros sinais conectados. Posicione o potenciômetro perto do centro. Grave o programa e abra o Monitor Serial em 115200 baud.

```cpp
#include <Arduino.h>
#include <ES32Lab.h>

ES_Analog sensor(P_POT1);

void setup() {
    Serial.begin(115200);
    sensor.begin();
}

void loop() {
    Serial.println(sensor.read());
    delay(500);
}
```

Gire POT1 devagar. A cada meio segundo, o Monitor Serial mostra uma contagem entre **0 e 4095**. O número 2048 corresponde aproximadamente ao meio da escala de contagens. Para saber a tensão no pino em milivolts, use [`readMilliVolts()`](#metodo-milivolts).

**Apareceu 65535?** Esse número é `ES_Analog::INVALID`, um aviso de que a leitura está indisponível. Descarte-o antes de fazer contas. Confira se [`begin()`](#metodo-begin) retornou `true` e se o pino pertence ao ADC1. Consulte [`readDetails()`](#metodo-detalhes) para ver os avisos.

Os próximos trechos usam o mesmo objeto `sensor`. Experimente uma opção de cada vez.

[Voltar ao índice](#índice)

---

## Construtor e configuração

<a id="metodo-construtor"></a>

### `ES_Analog(pin)`

Crie um objeto por entrada. O construtor guarda o número do pino sem acessar o hardware.

#### Sintaxe

```cpp
explicit ES_Analog(int pin);
```

#### Parâmetros

**`pin`** é o número do GPIO ligado ao ADC1. Informe um inteiro de 32 a 39. Escolha um pino disponível no módulo e livre de outras fontes de sinal.

#### Retorno

O construtor não retorna valor. Um número fora de 32 a 39 fará `begin()` retornar `false`. Um número aceito ainda pode corresponder a um pino indisponível na placa.

#### Exemplo

```cpp
ES_Analog sensor(P_POT1);
```

| Exemplo de objeto | Entrada na ES32Lab |
|---|---|
| `ES_Analog sensor(P_POT1);` | GPIO36, ligado a POT1 ou ao LDR conforme o jumper |
| `ES_Analog secondSensor(P_POT2);` | GPIO39, ligado a POT2 ou ao termistor conforme o jumper |
| `ES_Analog externalInput(P35);` | GPIO35, para um sinal externo compatível |
| `ES_Analog voltageInput(P_VOLT);` | GPIO34, para a saída do divisor de tensão quando conectado |

Confira a posição do jumper de cada entrada antes de ligar a placa. Em `P_VOLT`, a classe lê a tensão no pino, depois da divisão. Para calcular a tensão antes do divisor, use a relação entre os resistores do circuito.

<a id="metodo-begin"></a>

### `begin()`

Chame uma vez em `setup()`. O método verifica os parâmetros solicitados, prepara o conversor de calibração e solicita ao Arduino a configuração do pino e da atenuação máxima.

#### Sintaxe

```cpp
bool begin(size_t samples = 8, Filter filter = TRIMMED);
```

#### Parâmetros

| Parâmetro | Valores e efeito |
|---|---|
| `samples` | De 1 a 64 amostras por resultado. O padrão é 8. Mais amostras aumentam o tempo de aquisição. |
| `filter` | Define como combinar as amostras. O padrão é `ADC_TRIMMED`. |

Os dois parâmetros são opcionais. Chamar `sensor.begin()` equivale a `sensor.begin(8, ADC_TRIMMED)`. Para mudar só a quantidade, use `sensor.begin(16)`. O filtro continua sendo `ADC_TRIMMED` e a média usa 14 das 16 amostras.

| Filtro | Como calcula o resultado | Quando experimentar |
|---|---|---|
| `ADC_MEAN` | Soma todas as amostras e divide pela quantidade. | Para acompanhar um sinal estável, aproveitando todas as amostras. |
| `ADC_TRIMMED` | Descarta uma ocorrência do menor valor e uma do maior. Calcula a média dos valores restantes. | Para reduzir o efeito de picos isolados. Com 8 amostras, usa 6 na média. |
| `ADC_MEDIAN` | Calcula a mediana exata. Em ordem crescente, usa o valor central se a quantidade for ímpar ou a média dos dois centrais se for par. | Para reduzir a influência de vários valores extremos no mesmo lote. |

Com uma ou duas amostras, os três filtros usam todas. As médias são arredondadas para a contagem inteira mais próxima. Em caso de empate, o arredondamento é para cima. Por exemplo, a mediana de 90, 100, 101 e 300 é a média de 100 e 101, devolvida como **101**.

Os nomes globais `ADC_MEAN`, `ADC_TRIMMED` e `ADC_MEDIAN` são constantes do tipo `ES_Analog::Filter`. Equivalem, respectivamente, a `ES_Analog::MEAN`, `ES_Analog::TRIMMED` e `ES_Analog::MEDIAN`.

#### Retorno

Retorna `true` se o número do GPIO, a quantidade de amostras e o filtro forem aceitos e o conversor de calibração estiver pronto. Retorna `false` se essas verificações falharem, inclusive em alvo incompatível. A falha desativa a aquisição até que `begin()` tenha sucesso. Reconfigurar preserva o ajuste do usuário.

**Pré-condição de 12 bits** · `begin()` não força nem confirma a resolução. Quando a aquisição usa `analogRead()`, uma amostra de 10 bits varia de 0 a 1023 e, portanto, cabe em 0 a 4095. Ela pode passar sem `BAD_INPUT` e produzir uma tensão incorreta. Mantenha os 12 bits antes da inicialização e durante o uso.

**Limite do diagnóstico** · O retorno `true` não confirma o funcionamento físico do GPIO, a aplicação correta da atenuação ou a ausência de falhas no ADC. Se a leitura parecer incoerente, confira a configuração, os jumpers e a resposta a um sinal conhecido.

#### Exemplo

```cpp
sensor.begin(16, ADC_MEAN);
// sensor.begin(16, ADC_TRIMMED);
// sensor.begin(16, ADC_MEDIAN);
```

No `setup()`, substitua `sensor.begin();` pelo trecho acima. Deixe apenas uma das três linhas sem o comentário `//`. No exemplo [Analog-Filters](../../examples/Analog/Analog-Filters/Analog-Filters.ino), troque a linha ativa e compare os resultados com POT1 na mesma posição.

**Por que os filtros dão resultados diferentes?** Imagine 16 amostras de um sinal que costuma ficar em 1000. Quatorze valem 1000 e as outras duas valem 1400 e 2200. O resultado de `read()` depende de quais valores entram no cálculo.

| Filtro | O que acontece com essas 16 amostras | Resultado |
|---|---|---:|
| `ADC_MEAN` | A média inclui os dois picos. | 1100 |
| `ADC_TRIMMED` | Saem um 1000 e o 2200. O 1400 continua entre os 14 valores usados. | 1029 |
| `ADC_MEDIAN` | Os dois valores centrais em ordem crescente são 1000. | 1000 |

Esse exemplo usa números fictícios. Se os picos fizerem parte do sinal que você quer medir, descartá-los pode esconder uma mudança real.

<a id="metodo-origem"></a>

### `usesFactoryCalibration()`

Consulte depois de um `begin()` bem-sucedido para saber de onde vêm os parâmetros de conversão. O exemplo abaixo substitui a linha `sensor.begin();` no `setup()` da primeira leitura.

#### Sintaxe

```cpp
bool usesFactoryCalibration() const;
```

#### Parâmetros

Nenhum.

#### Retorno

Retorna `true` quando o driver usa parâmetros individuais gravados no chip. Retorna `false` com a referência nominal de 1100 mV, antes do início ou após uma falha de inicialização.

#### Exemplo

```cpp
if (sensor.begin() && !sensor.usesFactoryCalibration()) Serial.println("Referência nominal");
```

Com a referência nominal, o aviso `DEFAULT_VREF` informa essa condição. A existência de uma curva do usuário é consultada separadamente em `hasCalibration()`.

[Voltar ao índice](#índice)

---

## Leitura imediata

<a id="metodo-read"></a>

### `read()`

Coleta as amostras em sequência e devolve a contagem filtrada. Use para acompanhar a posição de um potenciômetro ou comparar níveis. O valor permanece na escala do ADC. A calibração em milivolts não altera a contagem.

#### Sintaxe

```cpp
uint16_t read() const;
```

#### Parâmetros

Nenhum.

#### Retorno

Retorna uma contagem de **0 a 4095** ou `INVALID` se detectar falha na aquisição. As contagens 0 e 4095 são resultados possíveis e, sozinhas, não identificam o motivo de atingir o extremo.

#### Exemplo

```cpp
const uint16_t rawCount = sensor.read();
if (rawCount != ES_Analog::INVALID) Serial.println(rawCount);
```

A chamada aguarda a coleta do lote inteiro. Para executar outras tarefas entre as amostras, use [`poll()`](#metodo-poll).

<a id="metodo-milivolts"></a>

### `readMilliVolts()`

Coleta outro lote, converte para mV e aplica a curva do usuário, quando ativa. Use apenas quando puder dispensar os avisos.

#### Sintaxe

```cpp
uint16_t readMilliVolts() const;
```

#### Parâmetros

Nenhum.

#### Retorno

Retorna de **0 a 3300 mV** ou `INVALID` se houver erro detectado na aquisição ou conversão, se a contagem filtrada atingir um extremo ou se a curva não cobrir a leitura.

#### Exemplo

```cpp
const uint16_t milliVolts = sensor.readMilliVolts();
if (milliVolts != ES_Analog::INVALID) Serial.println(milliVolts / 1000.0f, 3);
```

O exemplo divide o valor por 1000 e mostra a tensão em volts com três casas decimais. Este atalho pode fornecer um número fora da faixa recomendada. Chamar `read()` e depois `readMilliVolts()` produz dois lotes diferentes. Veja [Analog-MilliVolts](../../examples/Analog/Analog-MilliVolts/Analog-MilliVolts.ino).

<a id="metodo-detalhes"></a>

### `readDetails()`

Coleta um lote completo em sequência. A chamada aguarda a aquisição. Use este método para comparar a contagem, a tensão e os avisos do mesmo lote.

#### Sintaxe

```cpp
Reading readDetails() const;
```

#### Parâmetros

Nenhum.

#### Retorno

Retorna um `ES_Analog::Reading`. Confira `reading.inRange()` antes de usar a tensão. O código `ES_Analog::INVALID` vale 65535 e representa um campo numérico indisponível. Descarte-o antes de fazer contas.

#### Exemplo

```cpp
const ES_Analog::Reading reading = sensor.readDetails();
if (reading.inRange()) {
    Serial.printf("ADC=%u   %u mV\n", unsigned(reading.raw), unsigned(reading.milliVolts));
} else {
    Serial.printf("Confira a entrada   flags=0x%02X\n", unsigned(reading.flags));
}
```

Se aparecer `1520 mV`, a tensão estimada no pino é de **1,52 V**. Se aparecer `flags=0x04`, a estimativa ultrapassou a faixa recomendada. Veja os [avisos em `flags`](#avisos-em-flags) e o exemplo [Analog-Reading](../../examples/Analog/Analog-Reading/Analog-Reading.ino).

[Voltar ao índice](#índice)

---

## Interpretação do resultado

### `ES_Analog::Reading`

| Campo | Significado |
|---|---|
| `raw` | Contagem filtrada de 0 a 4095 |
| `minRaw`, `maxRaw` | Menor e maior amostra antes do filtro, em contagens de 0 a 4095 |
| `factoryMilliVolts` | Estimativa original do driver em mV, antes do ajuste do usuário. Pode usar a referência nominal de 1100 mV |
| `milliVolts` | Tensão final em mV. Sem ajuste, coincide com a estimativa do driver |
| `flags` | Conjunto de avisos e erros. Zero indica ausência de avisos |

Um `Reading` recém-criado começa com `BAD_INPUT` e os demais campos em `INVALID`. Após uma aquisição bem-sucedida, `reading.maxRaw - reading.minRaw` mostra a variação entre os extremos, inclusive se o filtro os descartou.

Nos exemplos de `Reading`, `reading` é o resultado de `sensor.readDetails()`.

<a id="metodo-valid"></a>

### `Reading::valid()`

Consulte um resultado de `readDetails()` ou um lote concluído por `poll()` para saber se existe uma tensão final numérica.

#### Sintaxe

```cpp
bool valid() const;
```

#### Parâmetros

Nenhum.

#### Retorno

Retorna `true` se `milliVolts` for diferente de `INVALID` e `false` caso contrário. Um valor numérico ainda pode ter avisos de faixa ou recorte.

#### Exemplo

```cpp
const ES_Analog::Reading reading = sensor.readDetails();
if (!reading.valid()) Serial.println("Tensão indisponível");
```

<a id="metodo-inrange"></a>

### `Reading::inRange()`

Faça esta verificação antes de usar a tensão no projeto.

#### Sintaxe

```cpp
bool inRange() const;
```

#### Parâmetros

Nenhum.

#### Retorno

Retorna `true` quando há tensão final disponível, a estimativa do driver está entre **150 e 2450 mV**, inclusive, e nenhuma amostra chegou a 0 ou 4095. Retorna `false` nos demais casos. A verificação de faixa usa a estimativa anterior à correção do usuário.

#### Exemplo

```cpp
const ES_Analog::Reading reading = sensor.readDetails();
if (reading.valid() && !reading.inRange()) Serial.println("Há um valor, mas confira os avisos.");
```

Uma amostra em 4095 pode ser descartada pelo filtro e ainda gerar `CLIPPED`. Assim, uma leitura pode passar em `valid()` e falhar em `inRange()`.

### Avisos em `flags`

| Bit | Nome | Como interpretar |
|---|---|---|
| `0x01` | `BAD_INPUT` | Estado inicial, ausência de `begin()` válido, falha detectada no mapeamento do canal ou amostra fora de 0 a 4095. Não verifica a resolução. |
| `0x02` | `LOW_RANGE` | Estimativa original do driver abaixo de 150 mV ou contagem filtrada igual a 0. |
| `0x04` | `HIGH_RANGE` | Estimativa original do driver acima de 2450 mV ou contagem filtrada igual a 4095. |
| `0x08` | `CLIPPED` | Alguma amostra atingiu 0 ou 4095. Se a contagem filtrada atingir um extremo, as duas tensões ficam indisponíveis. |
| `0x10` | `OUTSIDE_CAL` | A estimativa original está fora da curva. `milliVolts` fica indisponível. |
| `0x20` | `DEFAULT_VREF` | O driver usa a referência nominal. Sozinho, esse aviso permite `inRange()` verdadeiro. |
| `0x40` | `CAL_ERROR` | O driver falhou ao converter para mV ou produziu um valor fora de 0 a 3300 mV. |

**Uma contagem zero ou o aviso `CLIPPED`, por si só, não revela a causa do problema.** O código zero pode corresponder a mais de uma tensão muito baixa. Confira a fonte, o GND, a posição do jumper e a resolução antes de interpretar o resultado. Um zero em `flags` significa apenas que nenhum aviso foi sinalizado.

Os bits se combinam. Por exemplo, `0x0C` reúne `HIGH_RANGE` e `CLIPPED`. Teste um bit com `&` para encontrá-lo mesmo que haja outros avisos.

```cpp
if (reading.flags & ES_Analog::CLIPPED) Serial.println("Amostra no limite do ADC");
```

[Voltar ao índice](#índice)

---

## Leitura espaçada

<a id="metodo-poll"></a>

### `poll(batch, out)`

Intercale a aquisição com outras tarefas do `loop()`. Cada chamada coleta no máximo uma amostra. O programa escolhe o intervalo entre chamadas. Os três filtros de [`begin()`](#metodo-begin) funcionam com `poll()`.

#### Sintaxe

```cpp
bool poll(Batch &batch, Reading &out) const;
```

#### Parâmetros

| Parâmetro obrigatório | Uso |
|---|---|
| `batch` | Um `ES_Analog::Batch` por entrada. Conserva entre chamadas os dados necessários ao filtro. Declare-o como global ou `static`. |
| `out` | Um `ES_Analog::Reading` que recebe o resultado completo ou o erro. |

#### Retorno

Retorna `false` enquanto o lote está incompleto e mantém `out` intacto. Retorna `true` quando entrega um novo resultado, inclusive em caso de erro. Confira `out.inRange()`. O próximo lote começa automaticamente.

#### Exemplo

No programa da [primeira leitura](#primeira-leitura), mantenha tudo até a linha `ES_Analog sensor(P_POT1);`, inclusive. Substitua o restante pelo trecho abaixo.

```cpp
ES_Analog::Batch batch;
ES_Analog::Reading reading;
ES_TimeInterval sampleTimer;
ES_TimeInterval printTimer;
bool ready = false;

void setup() {
    Serial.begin(115200);
    ready = sensor.begin(16);
    if (!ready) Serial.println("Falha ao iniciar o ADC1.");
}

void loop() {
    if (ready && sampleTimer.intervalMicros(500)) {
        if (sensor.poll(batch, reading) && printTimer.intervalMillis(250)) {
            if (reading.inRange()) {
                Serial.printf("Tensão no pino = %u mV\n", unsigned(reading.milliVolts));
            } else {
                Serial.printf("Avisos do ADC (flags) = 0x%02X\n", unsigned(reading.flags));
            }
        }
    }
    // Other short tasks can run here. | Outras tarefas curtas podem rodar aqui.
}
```

Com 16 amostras, há 15 intervalos de 500 µs, cerca de 7,5 ms entre a primeira e a última conversão. Outras tarefas podem aumentar esse tempo. O Monitor Serial recebe atualizações aproximadamente a cada 250 ms. A saída `Tensão no pino = 1520 mV` indica 1,52 V. Em `Avisos do ADC (flags) = 0x04`, o código hexadecimal indica `HIGH_RANGE`. Consulte a [tabela de avisos](#avisos-em-flags) e o exemplo [Analog-SpacedSampling](../../examples/Analog/Analog-SpacedSampling/Analog-SpacedSampling.ino).

<a id="metodo-reset"></a>

### `Batch::reset()`

Descarte um lote parcial quando mudar a fonte do sinal ou a configuração durante a coleta.

#### Sintaxe

```cpp
void reset();
```

#### Parâmetros

Nenhum.

#### Retorno

Sem retorno (`void`). Pode ser chamado com o lote vazio. A próxima chamada a `poll()` começa uma nova aquisição. O último `Reading` e a curva permanecem intactos.

#### Exemplo

```cpp
batch.reset();
```

Use o objeto `batch` do exemplo de [`poll()`](#metodo-poll). Ao reconfigurar o filtro ou a quantidade de amostras com `begin()`, chame `batch.reset()` antes de retomar a coleta.

[Voltar ao índice](#índice)

---

## Calibração por canal

O driver já fornece uma estimativa sem instrumento externo. O ajuste opcional modifica a tensão de `readMilliVolts()` e o campo `milliVolts` de `readDetails()` e `poll()`. A contagem retornada por `read()` permanece igual para as mesmas amostras.

Para verificar a exatidão, compare a estimativa original do driver com uma tensão conhecida **no mesmo pino e no mesmo GND**. Se houver um desvio repetível, comece com dois pontos bem separados que cubram a faixa de interesse.

### `ES_Analog::Point`

Cada ponto é um par `{measuredMv, referenceMv}` de inteiros em mV. O primeiro valor vem de `factoryMilliVolts`, a estimativa original do driver. O segundo vem da referência externa para o mesmo sinal estável. Por exemplo, `{410, 400}` indica que o driver estimou 410 mV e o multímetro indicou 400 mV.

**Todos os números de calibração abaixo são fictícios.** Substitua-os pelos valores do seu canal.

<a id="metodo-captura"></a>

### `capturePoint(referenceMv, out)`

Obtenha um par sem digitar a leitura do ADC. O método coleta um novo lote usando a estimativa original do driver, mesmo quando já existe uma curva ativa.

#### Sintaxe

```cpp
bool capturePoint(uint16_t referenceMv, Point &out) const;
```

#### Parâmetros

- **`referenceMv`** recebe a tensão conhecida no pino, em mV inteiros de 150 a 2450.
- **`out`** recebe uma variável `ES_Analog::Point` para guardar o par. Ambos os argumentos são obrigatórios.

#### Retorno

Retorna `true` ao preencher o par. Retorna `false` e preserva `out` se a referência ou a estimativa original sair da faixa, se houver recorte ou se a leitura falhar. A captura não ativa nem altera uma curva.

#### Exemplo

```cpp
ES_Analog::Point lowPoint;
if (sensor.capturePoint(400, lowPoint)) Serial.println(lowPoint.measuredMv);
```

Use `400` somente quando a referência indicar 400 mV. Mude a tensão e espere estabilizar antes de registrar o ponto superior. O [assistente serial](../../examples/Analog/Analog-CalibrationAssistant/Analog-CalibrationAssistant.ino) ajuda a obter os dois pares. Para usá-los em [Analog-TwoPointCalibration](../../examples/Analog/Analog-TwoPointCalibration/Analog-TwoPointCalibration.ino), substitua `lowPoint` e `highPoint` e defina `applyCalibration = true`.

<a id="metodo-calibracao-dois-pontos"></a>

### `setCalibration(low, high)`

Ajuste uma reta entre dois níveis de tensão. A classe copia os dois pares para o próprio objeto.

#### Sintaxe

```cpp
bool setCalibration(Point low, Point high);
```

#### Parâmetros

- **`low`** é o ponto inferior, com a estimativa original e a referência em mV.
- **`high`** é o ponto superior. Os dois campos precisam ser maiores que os respectivos campos de `low`.

Os dois argumentos são obrigatórios. Cada coordenada deve estar entre **0 e 3300 mV**.

#### Retorno

Retorna `true` ao ativar a reta. Retorna `false` se um par for inválido e preserva a curva anterior.

#### Exemplo

```cpp
const ES_Analog::Point lowPoint = {410, 400};
const ES_Analog::Point highPoint = {2225, 2200};
if (!sensor.setCalibration(lowPoint, highPoint)) Serial.println("Confira os dois pontos");
```

Com esses pares, uma estimativa original do driver de 410 mV passa a 400 mV. A classe interpola os valores intermediários e arredonda para o mV mais próximo. Se a estimativa original ficar abaixo de 410 ou acima de 2225 mV, a classe sinaliza `OUTSIDE_CAL` e deixa a tensão final em `INVALID`.

<a id="metodo-calibracao-tabela"></a>

### `setCalibration(points, count)`

Use uma tabela quando os desvios intermediários justificarem mais de uma reta.

#### Sintaxe

```cpp
bool setCalibration(const Point *points, size_t count);
```

#### Parâmetros

- **`points`** aponta para a tabela de pares. Cada coluna deve crescer estritamente e conter valores entre **0 e 3300 mV**.
- **`count`** informa o número real de pontos da tabela, de **2 a 255**. Ambos os argumentos são obrigatórios.

**Confira o tamanho da tabela.** A classe verifica se `count` está entre 2 e 255, mas não tem como descobrir quantos elementos existem no vetor. Um valor maior que o tamanho real pode causar leitura fora dos limites. Calcule `count` com `sizeof` onde o vetor foi declarado, como no exemplo abaixo.

#### Retorno

Retorna `true` ao ativar a tabela. Ponteiro nulo, quantidade fora da faixa ou coordenadas inválidas, repetidas ou fora de ordem fazem o método retornar `false` sem alterar o ajuste anterior.

Com dois pontos, a classe copia os pares. Com três ou mais, guarda apenas o **endereço da tabela**. Mantenha a tabela disponível e inalterada durante todo o uso. A declaração `static const` do exemplo atende a esse requisito.

#### Exemplo

```cpp
static const ES_Analog::Point points[] = {
    {410, 400}, {1210, 1200}, {2225, 2200}
};
const size_t count = sizeof(points) / sizeof(points[0]);
if (!sensor.setCalibration(points, count)) Serial.println("Tabela rejeitada");
```

Uma estimativa de 810 mV fica no meio do primeiro trecho e produz 800 mV. A classe interpola entre os pontos vizinhos e não extrapola além da tabela.

<a id="metodo-ajuste-ativo"></a>

### `hasCalibration()`

Consulte se há um ajuste adicional do usuário.

#### Sintaxe

```cpp
bool hasCalibration() const;
```

#### Parâmetros

Nenhum.

#### Retorno

Retorna `true` com uma reta ou tabela ativa e `false` inicialmente ou depois de removê-la. O resultado independe de `usesFactoryCalibration()`. Ambos podem ser verdadeiros.

#### Exemplo

```cpp
if (sensor.hasCalibration()) Serial.println("Ajuste do usuário ativo");
```

<a id="metodo-remover-ajuste"></a>

### `clearCalibration()`

Volte à estimativa do driver. Pode ser chamado mesmo sem uma curva ativa.

#### Sintaxe

```cpp
void clearCalibration();
```

#### Parâmetros

Nenhum.

#### Retorno

Sem retorno (`void`). Na próxima leitura válida, `milliVolts` e `factoryMilliVolts` voltarão a coincidir.

#### Exemplo

```cpp
sensor.clearCalibration();
```

### Como validar e reutilizar o ajuste

1. Espere o sinal estabilizar em cada ponto. O código de uma saída DAC, sozinho, não fornece uma referência de tensão conhecida.
2. Confira a correção com tensões entre os pontos da curva que você não usou para calibrar. Compare `factoryMilliVolts` e `milliVolts` do mesmo lote com a referência.
3. Guarde os pares no programa e reaplique-os no `setup()`. A classe mantém o ajuste em RAM e não escreve na flash. Reiniciar a placa apaga o ajuste ativo.
4. Reavalie o ajuste ao trocar de placa, canal, alimentação ou condição de rádio. A curva não recupera um sinal saturado nem elimina o ruído de transmissão.

[Voltar ao índice](#índice)

---

## Limites de uso

- A classe usa o ADC1 do ESP32 clássico na atenuação máxima. Mantenha a resolução padrão de **12 bits**. Reserve cada GPIO para uma única fonte e evite o uso simultâneo do ADC contínuo ou DMA. Se houver várias tarefas, inicialize e acesse o ADC uma por vez.
- A [faixa caracterizada do ADC](https://documentation.espressif.com/esp32_datasheet_en.pdf#page=43) é **150 a 2450 mV** nesta configuração. Os limites numéricos de uma tabela de calibração não ampliam essa faixa. Nunca conecte 5 V ou a alimentação externa de 9 V diretamente ao GPIO.
- Uma entrada sem sinal pode flutuar. Em sensores com alta impedância, espere o circuito estabilizar antes da leitura. Aumentar o número de amostras também torna a resposta mais lenta.
- A classe mantém Wi-Fi, Bluetooth e DAC como estão. Se houver transmissão de rádio, compare a estabilidade do mesmo sinal em repouso e durante o tráfego.
- Para obter temperatura, luminosidade ou outra grandeza, aplique à tensão medida a relação correspondente ao sensor e ao circuito.

[Voltar ao índice](#índice)

---

## Exemplos

| Sketch | O que experimentar |
|---|---|
| [`Analog-Basic`](../../examples/Analog/Analog-Basic/Analog-Basic.ino) | Gire POT1 e acompanhe a contagem de `read()` no Monitor Serial. |
| [`Analog-Filters`](../../examples/Analog/Analog-Filters/Analog-Filters.ino) | Escolha uma das alternativas de `begin()` e compare os três filtros. |
| [`Analog-MilliVolts`](../../examples/Analog/Analog-MilliVolts/Analog-MilliVolts.ino) | Leia a tensão no pino com `readMilliVolts()`. |
| [`Analog-Reading`](../../examples/Analog/Analog-Reading/Analog-Reading.ino) | Use `readDetails()` para acompanhar contagem, tensão e avisos do mesmo lote. |
| [`Analog-DisplayTFT`](../../examples/Analog/Analog-DisplayTFT/Analog-DisplayTFT.ino) | Acompanhe POT1 e POT2 no display TFT e compare os avisos. |
| [`Analog-SpacedSampling`](../../examples/Analog/Analog-SpacedSampling/Analog-SpacedSampling.ino) | Distribua as amostras no tempo com `poll()`. O exemplo não liga o Wi-Fi e funciona sem conexão de rede. |
| [`Analog-TwoPointCalibration`](../../examples/Analog/Analog-TwoPointCalibration/Analog-TwoPointCalibration.ino) | Substitua `lowPoint` e `highPoint` pelos pares medidos e defina `applyCalibration` como `true` para ativar a correção. |
| [`Analog-CalibrationAssistant`](../../examples/Analog/Analog-CalibrationAssistant/Analog-CalibrationAssistant.ino) | Informe duas tensões de referência pelo Monitor Serial e obtenha os pares para o exemplo [`Analog-TwoPointCalibration`](../../examples/Analog/Analog-TwoPointCalibration/Analog-TwoPointCalibration.ino). Nesse exemplo, ative `applyCalibration = true` para usar os pares. No assistente, envie `R` para recomeçar. |
| [`Analog-MultiPointCalibration`](../../examples/Analog/Analog-MultiPointCalibration/Analog-MultiPointCalibration.ino) | Preencha `points` com referências reais para P35. Depois defina `useCurve` como `true` e verifique os trechos entre os pontos. |

[Voltar ao índice](#índice)

---

| [Índice de classes contidas na LIB ES32Lab](../../README.md#classes-disponíveis) |
| :------: |
