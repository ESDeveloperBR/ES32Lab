| [Índice de classes contidas na LIB ES32Lab](../../README.md#classes-disponíveis) |
| :------: |

---

# Documentação da Classe ES_Analog

A classe `ES_Analog` gerencia a aquisição, a filtragem e a conversão de sinais analógicos nas entradas do **ADC1 do ESP32 clássico**. Cada instância representa uma entrada e mantém sua própria configuração de amostragem, filtro e calibração de tensão.

O conversor analógico-digital (ADC) representa cada amostra por uma **contagem de 12 bits**, entre 0 e 4095. A classe reúne as amostras de uma leitura em um **lote** e aplica o filtro às contagens. Quando o método solicita tensão, a classe converte a contagem filtrada em milivolts e aplica a correção opcional da entrada.

### **Principais Recursos**

- **Filtragem por entrada.** De 1 a 64 amostras por lote, com média aritmética, média com descarte dos extremos ou mediana.
- **Leitura imediata.** Acesso à contagem, à tensão ou ao conjunto de valores e avisos de uma mesma aquisição.
- **Leitura espaçada.** Aquisição de uma amostra por chamada, com intervalo definido pela aplicação.
- **Calibração de tensão.** Conversão pelos parâmetros do chip ou pela referência nominal, com ajuste adicional por dois pontos ou por tabela.
- **Diagnóstico.** Registro dos extremos de cada lote, detecção de recorte e indicação de falhas de aquisição e conversão.

---

## Índice

1. [Construtor](#construtor)
    - [`ES_Analog(int pin)`](#metodo-construtor)
2. [Configuração no `setup()`](#configuração-no-setup)
    - [`begin()`](#metodo-begin)
    - [Algoritmos de filtragem](#algoritmos-de-filtragem) · [`ADC_MEAN`](#adc_mean) · [`ADC_TRIMMED`](#adc_trimmed) · [`ADC_MEDIAN`](#adc_median)
    - [Comparação dos filtros](#comparação-dos-filtros)
    - [`usesFactoryCalibration()`](#metodo-origem)
3. [Leitura imediata](#leitura-imediata)
    - [`read()`](#metodo-read)
    - [`readMilliVolts()`](#metodo-milivolts)
    - [`readDetails()`](#metodo-detalhes)
4. [Interpretação do resultado](#interpretação-do-resultado)
    - [`ES_Analog::Reading`](#es_analogreading)
    - [`Reading::valid()`](#metodo-valid) · [`Reading::inRange()`](#metodo-inrange)
    - [Avisos em `flags`](#avisos-em-flags)
5. [Leitura espaçada](#leitura-espaçada)
    - [`poll(batch, out)`](#metodo-poll)
    - [`Batch::reset()`](#metodo-reset)
6. [Calibração por canal](#calibração-por-canal)
    - [`ES_Analog::Point`](#es_analogpoint)
    - [`capturePoint(referenceMv, out)`](#metodo-captura)
    - [`setCalibration(low, high)`](#metodo-calibracao-dois-pontos)
    - [`setCalibration(points, count)`](#metodo-calibracao-tabela)
    - [`hasCalibration()`](#metodo-ajuste-ativo) · [`clearCalibration()`](#metodo-remover-ajuste)
    - [Validação e persistência](#como-validar-e-reutilizar-o-ajuste)
7. [Limites de uso](#limites-de-uso)
8. [Exemplos oficiais](#exemplos-oficiais)

---

<a id="construtor-e-configuração"></a>

## Construtor

<a id="metodo-construtor"></a>

### `ES_Analog(int pin)`

Associa o objeto a uma entrada do ADC1. O construtor armazena o número do GPIO. A configuração do hardware ocorre em [`begin()`](#metodo-begin).

#### Sintaxe

```cpp
explicit ES_Analog(int pin);
```

#### Parâmetro

`pin` é o número do GPIO, de **32 a 39**. A disponibilidade física depende do módulo e dos circuitos conectados à entrada. Um número fora desse intervalo faz `begin()` retornar `false`.

| Identificador na ES32Lab | GPIO | Origem do sinal |
|---|---:|---|
| `P_POT1` | 36 | POT1 ou LDR, conforme o seletor |
| `P_POT2` | 39 | POT2 ou termistor, conforme o seletor |
| `P_VOLT` | 34 | Saída do divisor de tensão, quando conectado |
| `P35` | 35 | Sinal analógico externo, com o pino disponível |

A tensão informada pela classe é a que chega ao GPIO. Em `P_VOLT`, por exemplo, o cálculo da tensão antes do divisor depende da relação entre os resistores.

#### Declaração de uma instância

```cpp
ES_Analog sensor(P35);
```

Os trechos de código a seguir utilizam essa declaração de `sensor`. Cada trecho ilustra o uso de um método.

---

## Configuração no `setup()`

<a id="metodo-begin"></a>

### `begin()`

Configura a entrada, a quantidade de amostras por leitura e o algoritmo que combina essas amostras. Cada objeto pode usar uma configuração diferente.

#### Sintaxe

```cpp
bool begin(size_t samples = 8, Filter filter = TRIMMED);
```

#### Parâmetros

| Parâmetro | Tipo | Padrão | Valores aceitos |
|---|---|---|---|
| `samples` | `size_t` | `8` | De 1 a 64 conversões por lote |
| `filter` | `ES_Analog::Filter` | `ADC_TRIMMED` | `ADC_MEAN`, `ADC_TRIMMED` ou `ADC_MEDIAN` |

Os dois argumentos são opcionais. Para definir o filtro, informe primeiro a quantidade de amostras. O segundo argumento aceita também os nomes qualificados `ES_Analog::MEAN`, `ES_Analog::TRIMMED` e `ES_Analog::MEDIAN`.

| Chamada | Configuração efetiva |
|---|---|
| `sensor.begin()` | 8 amostras com `ADC_TRIMMED`. A média considera 6 valores. |
| `sensor.begin(16)` | 16 amostras com `ADC_TRIMMED`. A média considera 14 valores. |
| `sensor.begin(16, ADC_MEAN)` | Média das 16 amostras. |
| `sensor.begin(16, ADC_TRIMMED)` | Mesmo resultado de configuração que `sensor.begin(16)`. |
| `sensor.begin(15, ADC_MEDIAN)` | Oitavo valor das 15 amostras em ordem crescente. |

> **Atenção à ordem dos argumentos.** Para usar a mediana com oito amostras, escreva `sensor.begin(8, ADC_MEDIAN)`. Uma chamada como `sensor.begin(ADC_MEDIAN)` pode compilar porque o C++ converte a constante em número. Nessa chamada, o valor 2 ocupa a posição de `samples` e o filtro continua sendo `ADC_TRIMMED`.

#### Algoritmos de filtragem

Os filtros operam sobre as **contagens do lote atual**, antes da conversão em milivolts. Cada novo lote começa sem amostras do lote anterior. O resultado é inteiro. A classe arredonda para a contagem mais próxima e, em caso de empate, para cima.

##### `ADC_MEAN`

**Média aritmética.** Soma as `N` contagens e divide o total por `N`. Cada amostra tem o mesmo peso, inclusive os valores extremos.

**Quando utilizar.** É adequada para um sinal estável com pequenas oscilações distribuídas em torno do valor de interesse ou quando todas as variações devem contribuir para a média. Um pico de grande amplitude desloca o resultado proporcionalmente à sua intensidade.

##### `ADC_TRIMMED`

**Média com descarte dos extremos.** Para `N ≥ 3`, subtrai da soma uma ocorrência do menor valor e uma do maior. Divide o restante por `N − 2`. Se o mínimo ou o máximo se repetir, as demais ocorrências continuam no cálculo.

**Quando utilizar.** É o filtro padrão. Reduz a influência de um pico alto e de um pico baixo isolados, mantendo a média dos demais valores. Se o lote contiver vários picos do mesmo lado, alguns ainda participarão da média.

##### `ADC_MEDIAN`

**Mediana.** Considera as amostras em ordem crescente. Para uma quantidade ímpar, seleciona a contagem central. Para uma quantidade par, calcula a média das duas contagens centrais. Se elas forem 100 e 101, o resultado será 101.

**Quando utilizar.** É útil quando ocorrem vários picos no mesmo lote e a maior parte das amostras permanece próxima do sinal de interesse. Um valor extremo pode aumentar muito sem alterar a mediana, desde que as posições centrais permaneçam iguais. A seleção desses valores exige mais processamento do que as duas médias.

#### Comparação dos filtros

Considere um lote com **16 amostras**, das quais 14 valem 1000, uma vale 1400 e outra vale 2200. A soma é 17600 contagens.

| Filtro | Cálculo sobre o mesmo lote | Resultado de `read()` |
|---|---|---:|
| `ADC_MEAN` | `17600 ÷ 16` | 1100 |
| `ADC_TRIMMED` | `(17600 − 1000 − 2200) ÷ 14`, com arredondamento | 1029 |
| `ADC_MEDIAN` | A 8ª e a 9ª posições valem 1000. A média de ambas é 1000. | 1000 |

O valor 1400 ainda influencia a média com descarte porque o filtro remove apenas um máximo. Se os picos forem parte do fenômeno medido, a média com descarte e a mediana podem ocultar essa variação. Os campos `minRaw` e `maxRaw` de [`readDetails()`](#metodo-detalhes) preservam os extremos anteriores à filtragem.

**Quantidade de amostras.** Com uma amostra, os três filtros devolvem a própria contagem. Com duas, todos devolvem a média do par. Com três, `ADC_TRIMMED` e `ADC_MEDIAN` devolvem o mesmo valor central. Aumentar `samples` pode estabilizar a leitura, mas prolonga a aquisição e reduz a capacidade de acompanhar variações rápidas.

#### Inicialização e retorno

O método prepara a conversão de tensão e faz uma leitura de inicialização do GPIO, descartada antes de qualquer lote. Em seguida, solicita a atenuação `ADC_11db`. A aplicação deve manter o ADC na resolução de **12 bits**. O método não altera nem verifica a resolução global.

- **`true`** indica que os parâmetros foram aceitos e que a conversão de tensão foi inicializada. O retorno não confirma a ligação elétrica, a resolução nem a aplicação da atenuação pelo hardware.
- **`false`** indica pino inválido, quantidade ou filtro incompatível, alvo sem suporte ou falha ao preparar o conversor. As leituras ficam desativadas até uma nova chamada bem-sucedida.

Uma nova chamada a `begin()` preserva a curva de calibração do usuário, inclusive em caso de falha. Se houver uma leitura espaçada em andamento, use [`batch.reset()`](#metodo-reset) antes de retomar a aquisição.

#### Exemplo de configuração

```cpp
ES_Analog secondSensor(P36);
bool sensorReady = false;
bool secondSensorReady = false;

void setup() {
    sensorReady = sensor.begin(16, ADC_MEAN);
    secondSensorReady = secondSensor.begin(15, ADC_MEDIAN);
}
```

Nesse caso, a entrada P35 usa a média de 16 amostras e P36 usa a mediana de 15 amostras. Cada retorno permite verificar a inicialização da respectiva entrada de forma independente.

<a id="metodo-origem"></a>

### `usesFactoryCalibration()`

Identifica a origem dos parâmetros que o driver utiliza para converter contagens em milivolts.

```cpp
bool usesFactoryCalibration() const;
```

O método não recebe parâmetros.

**Retorno.** Devolve `true` após uma inicialização bem-sucedida com os dados individuais gravados no chip. Retorna `false` quando o driver usa a referência nominal de **1100 mV**, antes de `begin()` ou após uma falha de inicialização.

Consulte o método após confirmar o retorno de `begin()`. A existência de uma curva adicional criada pela aplicação é indicada separadamente por [`hasCalibration()`](#metodo-ajuste-ativo).

[Voltar ao índice](#índice)

---

## Métodos da Classe

### Leitura imediata

Cada chamada aos três métodos abaixo adquire um lote completo antes de retornar. Duas chamadas consecutivas usam amostras diferentes. Para associar contagem e tensão ao mesmo lote, conserve o resultado de uma única chamada a `readDetails()`.

| Método | Tipo de retorno | Informação |
|---|---|---|
| [`read()`](#metodo-read) | `uint16_t` | Contagem filtrada |
| [`readMilliVolts()`](#metodo-milivolts) | `uint16_t` | Tensão final no GPIO |
| [`readDetails()`](#metodo-detalhes) | `ES_Analog::Reading` | Contagem, extremos, tensões e avisos do mesmo lote |

A constante `ES_Analog::INVALID` vale **65535** (`0xFFFF`). Indica que o valor solicitado está indisponível. Verifique esse marcador antes de utilizar um resultado numérico em cálculos.

<a id="metodo-read"></a>

#### `read()`

```cpp
uint16_t read() const;
```

O método não recebe parâmetros.

**Retorno.** Devolve a contagem filtrada de **0 a 4095** ou `INVALID` se a aquisição falhar.

O método evita a conversão para milivolts. A calibração de tensão do usuário não modifica a contagem. Os extremos 0 e 4095 são resultados possíveis e podem indicar recorte. Para identificar se **alguma** amostra atingiu um extremo, consulte `CLIPPED` em `readDetails()`.

<a id="metodo-milivolts"></a>

#### `readMilliVolts()`

```cpp
uint16_t readMilliVolts() const;
```

O método não recebe parâmetros.

**Retorno.** Devolve a tensão final entre 0 e 3300 mV, já corrigida pela curva do usuário quando ativa.

Retorna `INVALID` em caso de falha de aquisição ou conversão, contagem filtrada igual a 0 ou 4095, ou tensão original fora da curva ativa. Uma tensão numérica pode estar fora da faixa recomendada. Se a aplicação precisar validar a faixa, use `readDetails()` e consulte [`inRange()`](#metodo-inrange).

<a id="metodo-detalhes"></a>

#### `readDetails()`

```cpp
Reading readDetails() const;
```

O método não recebe parâmetros.

**Retorno.** Devolve um objeto `ES_Analog::Reading` preenchido a partir de um único lote. O objeto também informa falhas. Um erro de conversão pode deixar a contagem disponível e as tensões inválidas.

```cpp
const ES_Analog::Reading result = sensor.readDetails();
if (result.inRange()) {
    Serial.printf("ADC = %u, tensão = %u mV\n",
                  unsigned(result.raw), unsigned(result.milliVolts));
} else {
    Serial.printf("Avisos = 0x%02X\n", unsigned(result.flags));
}
```


[Voltar ao índice](#índice)

---

### Interpretação do resultado

#### `ES_Analog::Reading`

Estrutura devolvida por `readDetails()` e preenchida por `poll()`. Todos os campos se referem ao mesmo lote.

| Campo | Tipo | Significado |
|---|---|---|
| `raw` | `uint16_t` | Contagem após a filtragem |
| `minRaw` | `uint16_t` | Menor contagem antes da filtragem |
| `maxRaw` | `uint16_t` | Maior contagem antes da filtragem |
| `factoryMilliVolts` | `uint16_t` | Estimativa original do driver em mV, inclusive quando ele utiliza a referência nominal |
| `milliVolts` | `uint16_t` | Tensão final em mV. Sem ajuste do usuário, coincide com `factoryMilliVolts`. |
| `flags` | `uint8_t` | Conjunto de avisos combinados por bits |

Uma estrutura recém-criada começa com `BAD_INPUT` e os cinco campos numéricos de medição em `INVALID`. Quando `raw` está disponível, a diferença `maxRaw - minRaw` fornece a amplitude das contagens observadas no lote, inclusive das amostras que o filtro descartou.

<a id="metodo-valid"></a>

#### `Reading::valid()`

```cpp
bool valid() const;
```

O método não recebe parâmetros.

**Retorno.** Devolve `true` quando `milliVolts` contém um valor diferente de `ES_Analog::INVALID` e `false` nos demais casos. O teste verifica apenas a disponibilidade da tensão final, que ainda pode ter avisos de faixa ou recorte.

<a id="metodo-inrange"></a>

#### `Reading::inRange()`

```cpp
bool inRange() const;
```

O método não recebe parâmetros.

**Retorno.** Devolve `true` quando há tensão final disponível e os avisos `LOW_RANGE`, `HIGH_RANGE` e `CLIPPED` estão ausentes. Nos demais casos devolve `false`. A verificação considera a tensão **antes da correção do usuário**, de 150 a 2450 mV inclusive, e os extremos de todas as amostras.

| Condição observada | `valid()` | `inRange()` |
|---|:---:|:---:|
| Tensão disponível dentro da faixa, sem recorte | `true` | `true` |
| Apenas o aviso `DEFAULT_VREF`, com tensão disponível | `true` | `true` |
| Tensão disponível, mas uma amostra atingiu 4095 e foi descartada pelo filtro | `true` | `false` |
| Tensão disponível, mas a estimativa original ficou abaixo de 150 mV | `true` | `false` |
| Contagem filtrada igual a 0 ou 4095, falha na conversão ou valor fora da curva ativa | `false` | `false` |

Ambos os métodos consultam a estrutura existente sem realizar outra aquisição.

#### Avisos em `flags`

| Máscara | Constante de `ES_Analog` | Condição e efeito |
|---|---|---|
| `0x01` | `BAD_INPUT` | Estado inicial, falta de inicialização válida, erro no mapeamento do canal ou amostra fora de 0 a 4095. A contagem e as tensões ficam indisponíveis. |
| `0x02` | `LOW_RANGE` | Estimativa original abaixo de 150 mV ou contagem filtrada igual a 0. |
| `0x04` | `HIGH_RANGE` | Estimativa original acima de 2450 mV ou contagem filtrada igual a 4095. |
| `0x08` | `CLIPPED` | Pelo menos uma amostra atingiu 0 ou 4095. Se a própria contagem filtrada atingir um extremo, as duas tensões ficam indisponíveis. |
| `0x10` | `OUTSIDE_CAL` | A estimativa original ficou fora do intervalo da curva ativa. `factoryMilliVolts` permanece disponível e `milliVolts` recebe `INVALID`. |
| `0x20` | `DEFAULT_VREF` | O driver usou a referência nominal de 1100 mV. Esse aviso, isoladamente, permite uma leitura válida dentro da faixa. |
| `0x40` | `CAL_ERROR` | O driver não conseguiu converter a contagem ou produziu um valor fora de 0 a 3300 mV. As duas tensões ficam indisponíveis. |

Os bits podem aparecer em conjunto. Por exemplo, `0x0C` combina `HIGH_RANGE` e `CLIPPED`. Para testar um aviso específico mesmo na presença de outros, use a operação bit a bit `&`.

```cpp
const auto result = sensor.readDetails();
const bool clipped = (result.flags & ES_Analog::CLIPPED) != 0;
```

Um valor zero de `flags` indica ausência dos avisos previstos pela classe. A resolução incorreta do ADC pode passar despercebida, pois as contagens de uma leitura de 10 bits também cabem no intervalo de 0 a 4095.

[Voltar ao índice](#índice)

---

### Leitura espaçada

<a id="metodo-poll"></a>

#### `poll(Batch &batch, Reading &out)`

Distribui a aquisição de um lote entre chamadas sucessivas. Cada chamada coleta **no máximo uma amostra**. A aplicação determina o intervalo entre elas. O método aceita os mesmos três filtros de [`begin()`](#metodo-begin).

```cpp
bool poll(Batch &batch, Reading &out) const;
```

**Parâmetros**

| Parâmetro | Função |
|---|---|
| `batch` | Referência ao acumulador `ES_Analog::Batch`. Mantenha um por entrada, com duração suficiente para atravessar todas as chamadas do lote. |
| `out` | Referência a um `ES_Analog::Reading` que recebe o resultado quando a aquisição termina ou falha. |

**Retorno**

- `false` indica que ainda faltam amostras. O conteúdo de `out` permanece inalterado.
- `true` indica que `out` recebeu um resultado. Uma falha pode encerrar o lote antes da última amostra prevista. Consulte `out.inRange()` ou examine `out.flags` para interpretar o resultado.

Após a entrega, a chamada seguinte inicia outro lote. Com 16 amostras separadas por 500 µs, decorrem 15 intervalos, ou 7,5 ms, entre a primeira e a última coleta, se a aplicação mantiver essa cadência. O próprio `poll()` não agenda as chamadas.

**Uso em uma função periódica**

```cpp
void sampleInput() {
    static ES_Analog::Batch batch;
    ES_Analog::Reading result;
    if (!sensor.poll(batch, result)) return;

    if (result.inRange()) {
        Serial.printf("Tensão = %u mV\n", unsigned(result.milliVolts));
    } else {
        Serial.printf("Avisos = 0x%02X\n", unsigned(result.flags));
    }
}
```

O acumulador é `static` para preservar as amostras entre chamadas. A variável `result` pode ser local porque só é consultada após `poll()` retornar `true`. Com 16 amostras por lote, a função entrega um resultado a cada 16 chamadas bem-sucedidas.

<a id="metodo-reset"></a>

#### `Batch::reset()`

```cpp
void reset();
```

Descarta as amostras parciais do acumulador. A próxima chamada a `poll()` inicia um novo lote. O método não recebe parâmetros e não retorna valor. A configuração da entrada, a calibração e os resultados já entregues permanecem intactos.

`poll()` reinicia automaticamente um lote parcial se detectar mudança de pino, quantidade de amostras ou filtro. Ao trocar a fonte de sinal, substituir a calibração ou repetir `begin()` com a mesma configuração, chame `batch.reset()` para iniciar uma aquisição independente.

[Voltar ao índice](#índice)

---

### Calibração por canal

A calibração do usuário associa a **estimativa original** de tensão a um **valor de referência** conhecido no mesmo GPIO. A classe aplica a correção após a conversão em milivolts. Os campos `raw`, `minRaw`, `maxRaw` e `factoryMilliVolts` preservam os valores anteriores à correção.

#### `ES_Analog::Point`

| Campo | Tipo | Significado |
|---|---|---|
| `measuredMv` | `uint16_t` | Estimativa do driver, obtida em `factoryMilliVolts` |
| `referenceMv` | `uint16_t` | Tensão de referência no mesmo pino, em milivolts |

A ordem de inicialização é `{measuredMv, referenceMv}`. O par `{410, 400}` associa uma estimativa de 410 mV a uma referência de 400 mV. Os valores numéricos desta seção são ilustrativos. Os pontos reais dependem da entrada e do circuito.

<a id="metodo-captura"></a>

#### `capturePoint(uint16_t referenceMv, Point &out)`

Obtém um novo lote para formar um ponto de calibração a partir de um sinal estável.

```cpp
bool capturePoint(uint16_t referenceMv, Point &out) const;
```

**Parâmetros**

- `referenceMv` é a tensão de referência no pino, de **150 a 2450 mV**, inclusive.
- `out` recebe o par formado pela estimativa original do driver e pela referência informada.

**Retorno.** Devolve `true` quando o ponto é válido. Retorna `false` e preserva `out` se a referência ou a tensão original estiver fora da faixa, se houver recorte ou se a aquisição ou conversão falhar.

O método não instala o ponto. A curva anterior continua ativa. Mesmo que a estimativa esteja fora dessa curva, a captura pode ter sucesso porque utiliza `factoryMilliVolts`.

```cpp
ES_Analog::Point lowPoint;
const bool captured = sensor.capturePoint(400, lowPoint);
```

<a id="metodo-calibracao-dois-pontos"></a>

#### `setCalibration(Point low, Point high)`

Define uma reta de correção entre dois pontos. É indicada quando o desvio de tensão pode ser representado por uma mudança de ganho e de deslocamento ao longo da faixa de interesse.

```cpp
bool setCalibration(Point low, Point high);
```

**Parâmetros.** `low` e `high` representam os limites inferior e superior. As duas coordenadas de cada ponto devem estar entre **0 e 3300 mV**. Tanto `measuredMv` quanto `referenceMv` de `high` devem ser estritamente maiores que os de `low`.

**Retorno.** Devolve `true` após copiar os dois pontos para o objeto. Retorna `false` se a validação falhar e mantém o ajuste anterior. Como os dois pontos são copiados, as variáveis de origem podem sair de escopo.

```cpp
const ES_Analog::Point low  = {410, 400};
const ES_Analog::Point high = {2225, 2200};
const bool applied = sensor.setCalibration(low, high);
```

**Cálculo.** Para uma estimativa original `x` entre `x₁` e `x₂`, a classe interpola os dois pares `(x₁, y₁)` e `(x₂, y₂)`. O resultado em milivolts é arredondado ao inteiro mais próximo, com empates para cima.

```text
y = y₁ + (x − x₁) × (y₂ − y₁) / (x₂ − x₁)
```

Com os pontos acima, uma estimativa original de 1015 mV resulta em 1000 mV. Os limites são inclusivos. Fora deles, a classe sinaliza `OUTSIDE_CAL` e devolve `INVALID` para a tensão final, sem extrapolar a reta.

<a id="metodo-calibracao-tabela"></a>

#### `setCalibration(const Point *points, size_t count)`

Aplica uma correção linear por trechos. É indicada quando o desvio muda ao longo da faixa e uma única reta não representa adequadamente as medições.

```cpp
bool setCalibration(const Point *points, size_t count);
```

**Parâmetros**

- `points` aponta para o primeiro elemento de uma tabela de `ES_Analog::Point`. O ponteiro deve ser válido.
- `count` é a quantidade de pontos, de **2 a 255**. As duas colunas devem crescer estritamente, sem repetições e com valores entre 0 e 3300 mV.

**Retorno.** Devolve `true` se a tabela for aceita. Retorna `false` para ponteiro nulo, quantidade inválida ou pontos que não atendam às condições. Uma tentativa rejeitada preserva a calibração anterior.

**Tempo de vida da tabela.** Com dois pontos, a classe copia os valores. Com três ou mais, guarda o endereço da tabela. Mantenha o vetor acessível e inalterado durante todo o uso da curva. Uma declaração `static const` atende a esse requisito.

```cpp
static const ES_Analog::Point points[] = {
    {410, 400}, {1210, 1200}, {2225, 2200}
};
const size_t count = sizeof(points) / sizeof(points[0]);
const bool applied = sensor.setCalibration(points, count);
```

Para cada leitura, a classe localiza os dois pontos vizinhos da estimativa original e aplica a mesma interpolação da versão de dois pontos. No primeiro trecho da tabela acima, 810 mV correspondem a 800 mV. Valores inferiores à primeira coordenada `measuredMv` ou superiores à última geram `OUTSIDE_CAL`.

<a id="metodo-ajuste-ativo"></a>

#### `hasCalibration()`

```cpp
bool hasCalibration() const;
```

O método não recebe parâmetros.

**Retorno.** Devolve `true` se houver uma reta ou tabela de calibração ativa no objeto e `false` em caso contrário. Essa condição independe da referência identificada por [`usesFactoryCalibration()`](#metodo-origem). Uma curva pode estar armazenada mesmo com a aquisição desativada.

<a id="metodo-remover-ajuste"></a>

#### `clearCalibration()`

```cpp
void clearCalibration();
```

Remove a correção do usuário e libera a referência à tabela externa, sem alterar seu conteúdo. Não recebe parâmetros nem retorna valor. O pino, o filtro, a quantidade de amostras e a conversão do driver permanecem configurados. Nas próximas conversões bem-sucedidas, `milliVolts` e `factoryMilliVolts` terão o mesmo valor.

#### Como validar e reutilizar o ajuste

Compare `factoryMilliVolts` e `milliVolts` do mesmo lote com uma referência independente, em tensões intermediárias que não participaram da calibração. A referência deve ser medida no mesmo pino e em relação ao mesmo GND. Verifique novamente os pontos quando alterar a placa, a entrada ou o circuito.

A classe mantém o ajuste em RAM. Para reutilizá-lo após uma reinicialização, guarde os pontos na aplicação e reaplique-os no `setup()`. O intervalo numérico aceito por `setCalibration()` não amplia a faixa de medição do ADC.

[Voltar ao índice](#índice)

---

## Limites de uso

- **Resolução e faixa.** A classe utiliza o ADC1 do ESP32 clássico com resolução de 12 bits e atenuação máxima. A faixa de **150 a 2450 mV** utilizada por `inRange()` corresponde à configuração de atenuação 3 na [tabela 4-4 da Espressif](https://documentation.espressif.com/esp32_datasheet_en.pdf#page=44).
- **Entrada elétrica.** Reserve cada GPIO para uma única fonte de sinal. Uma entrada desconectada pode apresentar valores flutuantes. Não aplique 5 V ou 9 V diretamente ao GPIO. Respeite os [limites elétricos do ESP32](https://documentation.espressif.com/esp32_datasheet_en.pdf#page=52).
- **Recursos compartilhados.** Evite o uso simultâneo do ADC1 em modo contínuo ou por DMA. Se houver várias tarefas, coordene a inicialização e as leituras para que apenas uma tarefa acesse o ADC por vez.
- **Grandeza medida.** A estimativa refere-se à tensão no pino. A conversão para luminosidade, temperatura ou tensão antes de um divisor depende das características do sensor e do circuito.

[Voltar ao índice](#índice)

---

<a id="exemplos"></a>

## Exemplos Oficiais

| Exemplo | Recurso demonstrado |
|---|---|
| [`Analog-Basic`](../../examples/Analog/Analog-Basic/Analog-Basic.ino) | Leitura da contagem de POT1 com `read()` e os parâmetros padrão |
| [`Analog-Filters`](../../examples/Analog/Analog-Filters/Analog-Filters.ino) | Seleção do algoritmo e da quantidade de amostras em `begin()` |
| [`Analog-MilliVolts`](../../examples/Analog/Analog-MilliVolts/Analog-MilliVolts.ino) | Estimativa da tensão no pino com `readMilliVolts()` |
| [`Analog-Reading`](../../examples/Analog/Analog-Reading/Analog-Reading.ino) | Interpretação da contagem, da tensão e dos avisos do mesmo lote |
| [`Analog-DisplayTFT`](../../examples/Analog/Analog-DisplayTFT/Analog-DisplayTFT.ino) | Monitoramento de duas entradas no display TFT |
| [`Analog-SpacedSampling`](../../examples/Analog/Analog-SpacedSampling/Analog-SpacedSampling.ino) | Controle do intervalo entre amostras com `poll()` |
| [`Analog-TwoPointCalibration`](../../examples/Analog/Analog-TwoPointCalibration/Analog-TwoPointCalibration.ino) | Ajuste linear por dois pontos |
| [`Analog-CalibrationAssistant`](../../examples/Analog/Analog-CalibrationAssistant/Analog-CalibrationAssistant.ino) | Captura de referências pelo Monitor Serial e geração dos pares de calibração |
| [`Analog-MultiPointCalibration`](../../examples/Analog/Analog-MultiPointCalibration/Analog-MultiPointCalibration.ino) | Correção por interpolação de uma tabela |

---

| [Índice de classes contidas na LIB ES32Lab](../../README.md#classes-disponíveis) |
| :------: |
