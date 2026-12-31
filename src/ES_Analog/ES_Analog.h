/**
 * @file ES_Analog.h
 * @brief ADC1 readings and optional voltage calibration for the classic ESP32.
 * | Leituras do ADC1 e calibração opcional de tensão para o ESP32 clássico.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#define ES_ANALOG_VERSION "0.3.0"

/**
 * @class ES_Analog
 * @brief Acquires and filters 12-bit ADC1 counts on the classic ESP32.
 * | Adquire e filtra contagens de 12 bits do ADC1 no ESP32 clássico.
 *
 * Each input has its own sample count, filter and optional voltage adjustment.
 * | Cada entrada tem quantidade de amostras, filtro e ajuste de tensão próprios.
 * read() returns counts. readMilliVolts() returns pin voltage in mV.
 * | read() retorna contagens. readMilliVolts() retorna a tensão no pino em mV.
 * readDetails() returns counts, voltages and flags from the same batch.
 * | readDetails() retorna contagens, tensões e avisos do mesmo lote.
 *
 * @note Factory calibration and filtering need no external instruments. An optional adjustment lives in RAM.
 * | A calibração de fábrica e o filtro dispensam instrumentos externos. O ajuste opcional fica na RAM.
 * The class leaves DAC outputs, radios and flash storage untouched.
 * | A classe não usa as saídas DAC, não controla rádios e não grava em flash.
 * @warning Reserve the channel, keep the default 12-bit resolution and coordinate ADC access across tasks.
 * | Reserve o canal, mantenha os 12 bits padrão e serialize o acesso ao ADC se usar várias tarefas.
 */
class ES_Analog {
private:
    // Immediate means store just the running totals. | As médias imediatas guardam só os acumuladores.
    struct Accumulator {
        uint32_t sum = 0;
        uint16_t lo = 4095, hi = 0;
        uint8_t used = 0, pin = 0, count = 0, kind = 0;
    };
    static constexpr uint8_t maxSamples = 64;
    static constexpr uint8_t medianCapacity = maxSamples / 2 + 1;

public:
    /// One filter per input. | Cada entrada pode usar um filtro diferente.
    enum Filter : uint8_t { MEAN, TRIMMED, MEDIAN };

    /// Flags can be combined. Test with if (r.flags & ES_Analog::CLIPPED). | Os avisos podem ser combinados. Use if (r.flags & ES_Analog::CLIPPED).
    enum Flag : uint8_t {
        /**
         * @brief Initial state, missing setup, invalid channel mapping or sample outside 0 to 4095.
         * | Estado inicial, falta de início válido, mapeamento de canal inválido ou amostra fora de 0 a 4095.
         * @warning This flag cannot verify ADC resolution. A 10-bit analogRead() result fits in 0 to 4095.
         * | Este aviso não verifica a resolução. Uma leitura de 10 bits de analogRead() cabe na faixa de 0 a 4095.
         */
        BAD_INPUT    = 0x01,
        LOW_RANGE    = 0x02,  ///< Filtered count of 0 or driver voltage below 150 mV. | Contagem filtrada 0 ou tensão original abaixo de 150 mV.
        HIGH_RANGE   = 0x04,  ///< Filtered count of 4095 or driver voltage above 2450 mV. | Contagem filtrada 4095 ou tensão original acima de 2450 mV.
        /**
         * @brief At least one sample reached 0 or 4095 before filtering.
         * | Pelo menos uma amostra chegou a 0 ou 4095 antes da filtragem.
         * @note Neither a zero count nor CLIPPED alone identifies the cause.
         * | Uma contagem zero ou o aviso CLIPPED, por si só, não identifica a causa.
         */
        CLIPPED      = 0x08,
        OUTSIDE_CAL  = 0x10,  ///< Outside the user curve. | Fora da curva do usuário.
        DEFAULT_VREF = 0x20,  ///< Nominal 1100 mV reference. | Referência nominal de 1100 mV.
        CAL_ERROR    = 0x40  ///< Driver conversion failed. | A conversão do driver falhou.
    };

    /// Error marker. Never interpret it as a voltage. | Código de erro. Nunca o interprete como tensão.
    enum : uint16_t { INVALID = 0xFFFF };

    /// Driver reading and reference at one stable voltage. | Leitura do driver e referência no mesmo patamar estável de tensão.
    struct Point {
        uint16_t measuredMv;  ///< Driver voltage before user correction. | Tensão do driver antes da correção do usuário.
        uint16_t referenceMv;  ///< Known voltage at the same pin. | Tensão de referência no mesmo pino.
    };

    /// All fields come from the same batch. | Todos os campos representam o mesmo lote.
    struct Reading {
        uint16_t raw = INVALID;  ///< Filtered count from 0 to 4095. | Contagem filtrada de 0 a 4095.
        uint16_t minRaw = INVALID;  ///< Minimum before filtering. | Mínimo antes do filtro.
        uint16_t maxRaw = INVALID;  ///< Maximum before filtering. | Máximo antes do filtro.
        uint16_t factoryMilliVolts = INVALID;  ///< Driver output, including nominal Vref. | Saída do driver, inclusive com Vref nominal.
        uint16_t milliVolts = INVALID;  ///< Final pin voltage. | Tensão final no pino.
        uint8_t flags = BAD_INPUT;  ///< Combined warnings. | Avisos combinados.

        /**
         * @brief Checks whether the final voltage is available.
         * | Verifica se a tensão final está disponível.
         * @return true if milliVolts differs from INVALID.
         * | Retorna true se milliVolts for diferente de INVALID.
         * @note A number may still carry range or clipping warnings. Prefer inRange() for normal use.
         * | Mesmo com um valor numérico, pode haver avisos de faixa ou recorte. Em geral, prefira inRange().
         */
        bool valid() const { return milliVolts != INVALID; }

        /**
         * @brief Checks the driver voltage and the raw samples before using a reading.
         * | Verifica a tensão do driver e as amostras brutas antes de usar uma leitura.
         * @return true for a valid result with a driver voltage of 150 to 2450 mV and no clipped samples.
         * | Retorna true para um resultado válido com tensão do driver de 150 a 2450 mV e sem recorte.
         * @note DEFAULT_VREF alone does not reject a reading. The range check precedes the user adjustment.
         * | O aviso DEFAULT_VREF sozinho não rejeita a leitura. A verificação de faixa precede o ajuste do usuário.
         */
        bool inRange() const {
            return valid() && !(flags & (LOW_RANGE | HIGH_RANGE | CLIPPED));
        }
    };

    /**
     * @brief Selects an ADC1 input without accessing the hardware.
     * | Seleciona uma entrada do ADC1 sem acessar o hardware.
     * @param pin Physical GPIO number from 32 to 39. Use a pin available on your board.
     * | Número físico do GPIO de 32 a 39. Use um pino disponível na sua placa.
     * @note Call begin() before acquisition. Invalid pin numbers cause begin() to fail.
     * | Chame begin() antes da aquisição. Um número de pino inválido faz begin() retornar false.
     */
    explicit ES_Analog(int pin);

    /**
     * @brief Validates the requested settings, prepares the calibration converter and requests pin setup.
     * | Valida os parâmetros, prepara o conversor de calibração e solicita a configuração do pino.
     * @pre Keep the ADC at 12 bits before calling begin() and while reading.
     * | Mantenha o ADC em 12 bits antes de chamar begin() e durante as leituras.
     * @param samples Number of conversions per reading, from 1 to 64. The default is 8.
     * | Número de conversões por leitura, de 1 a 64. O padrão é 8.
     * @param filter Choose one filter per input. | Escolha um filtro por entrada.
     * - ADC_MEAN averages all samples. Use it when every variation contributes to the result.
     *   | ADC_MEAN calcula a média de todas as amostras. Use quando toda variação importa.
     * - ADC_TRIMMED (default) removes one minimum and one maximum for 3 or more samples.
     *   | ADC_TRIMMED (padrão) descarta um mínimo e um máximo a partir de 3 amostras.
     *   Reduces isolated extremes. With 1 or 2 samples, all values are used.
     *   | Reduz o efeito de extremos isolados. Com 1 ou 2 amostras, usa todos os valores.
     * - ADC_MEDIAN takes the middle value in sorted order. For even counts it averages the middle pair.
     *   | ADC_MEDIAN usa o valor central em ordem crescente. Com quantidade par, faz a média dos dois centrais.
     *   Useful for repeated spikes when most samples represent the signal.
     *   | Útil para picos repetidos quando a maioria das amostras representa o sinal.
     * @note All three filters round to the nearest count, with ties rounded up.
     * | Os três filtros arredondam para a contagem mais próxima. Empates arredondam para cima.
     * @warning A single argument sets the sample count. Pass both arguments to select a filter.
     * | Um argumento define a quantidade de amostras. Para escolher o filtro, informe os dois argumentos.
     * @par Configuration alternatives | Alternativas de configuração
     * @code
     * sensor.begin();                 // 8 samples | 8 amostras, ADC_TRIMMED
     * sensor.begin(16);               // 16 samples | 16 amostras, ADC_TRIMMED
     * sensor.begin(16, ADC_MEAN);
     * sensor.begin(16, ADC_TRIMMED);
     * sensor.begin(15, ADC_MEDIAN);
     * @endcode
     * @return true if the pin number, sample count and filter pass validation and the calibration converter is ready.
     * | Retorna true se o número do GPIO, a quantidade de amostras e o filtro forem válidos e o conversor estiver pronto.
     * Otherwise returns false and disables reading until the next successful begin().
     * | Caso contrário, retorna false e desativa as leituras até o próximo begin() bem-sucedido.
     * @note The initial pin setup reading is discarded. By default, six of eight samples are averaged.
     * | A leitura de preparação do pino é descartada. Por padrão, a média usa seis de oito amostras.
     * Reconfiguring keeps the calibration. Reset any partial Batch before resuming poll().
     * | Reconfigurar preserva a calibração. Descarte o lote parcial com batch.reset() antes de retomar poll().
     * @warning A true result cannot rule out GPIO, attenuation or ADC faults. Resolution is not verified.
     * | O retorno true não exclui falhas de GPIO, atenuação ou ADC. A resolução não é verificada.
     * A 10-bit analogRead() sample can pass the range check without raising BAD_INPUT.
     * | Uma amostra de 10 bits de analogRead() pode passar pela verificação de faixa sem acionar BAD_INPUT.
     */
    bool begin(size_t samples = 8, Filter filter = TRIMMED);

    /**
     * @brief Identifies the source used by the driver's voltage conversion.
     * | Identifica a referência que o driver usa para converter a leitura em tensão.
     * @return true if begin() succeeded and the driver uses chip-specific calibration data.
     * | Retorna true se begin() teve sucesso e o driver usa dados de calibração específicos do chip.
     * @note Returns false before initialization, after a failed begin() or when using the nominal 1100 mV reference.
     * | Retorna false antes de iniciar, após falha em begin() ou ao usar a referência nominal de 1100 mV.
     */
    bool usesFactoryCalibration() const;

    /**
     * @brief Collects a new batch and filters the raw ADC counts without converting to voltage.
     * | Coleta um novo lote e filtra as contagens do ADC sem converter em tensão.
     * @return A count from 0 to 4095, or INVALID if acquisition failed.
     * | Retorna uma contagem de 0 a 4095 ou INVALID se a aquisição falhar.
     * @note INVALID is 65535. Voltage calibration does not change it.
     * | INVALID vale 65535. A calibração de tensão não altera a contagem.
     * @warning This shortcut omits warnings. The endpoint counts 0 and 4095 may indicate clipping.
     * | Este atalho omite os avisos. As contagens extremas 0 e 4095 podem indicar recorte.
     */
    uint16_t read() const;

    /**
     * @brief Collects a new batch and returns the final pin voltage.
     * | Coleta um novo lote e informa a tensão final no pino.
     * @return Millivolts after any user adjustment, or INVALID if the voltage is unavailable.
     * | Retorna a tensão em milivolts após o ajuste opcional ou INVALID se a tensão estiver indisponível.
     * @warning A numeric result may still be outside the recommended range. Check readDetails().inRange() on a single saved result.
     * | Mesmo uma tensão numérica pode estar fora da faixa recomendada. Guarde o resultado de readDetails() e consulte inRange().
     * @note Use readDetails() to obtain warnings and raw counts from the same batch.
     * | Use readDetails() para obter os avisos e as contagens brutas do mesmo lote.
     */
    uint16_t readMilliVolts() const { return readDetails().milliVolts; }

    /**
     * @brief Collects a complete batch and converts its filtered raw value to millivolts.
     * | Coleta um lote completo e converte o valor bruto filtrado em milivolts.
     * @return A Reading with raw counts, extremes, voltages and flags from the same batch.
     * | Retorna um objeto Reading com contagens, extremos, tensões e avisos do mesmo lote.
     * @note Store the result once and check its inRange() method before using milliVolts.
     * | Guarde o resultado em uma variável e confira inRange() antes de usar milliVolts.
     */
    Reading readDetails() const;

    /// Optional state for poll(). Keep one per input. | Estado opcional de poll(). Mantenha um por entrada.
    struct Batch {
        /**
         * @brief Discards the partial batch so the next poll() starts a new one.
         * | Descarta o lote parcial para que a próxima chamada a poll() inicie outro.
         * @note Call this when changing the signal or settings between samples.
         * | Chame este método ao trocar o sinal ou a configuração entre amostras.
         */
        void reset() { state.used = 0; }
    private:
        friend class ES_Analog;
        Accumulator state;
        // poll() can pause mid-median. | poll() pode pausar antes de completar a mediana.
        uint16_t lower[medianCapacity] = {};
    };

    /**
     * @brief Takes one sample per call so the sketch can choose the interval.
     * | Coleta uma amostra por chamada para que o programa escolha o intervalo.
     * @param batch Accumulator kept between calls. Use a separate Batch for each input.
     * | Acumulador mantido entre chamadas. Use um Batch para cada entrada.
     * @param out Destination for the next result. It stays unchanged while samples accumulate.
     * | Destino do próximo resultado. Permanece inalterado durante a coleta.
     * @return false while collecting. Returns true when out receives a result, including an error.
     * | Retorna false durante a coleta e true quando out recebe um resultado, inclusive em caso de erro.
     * @note Check out.inRange() after a true return. The next call starts another batch.
     * | Quando o retorno for true, confira out.inRange(). A chamada seguinte inicia outro lote.
     */
    bool poll(Batch &batch, Reading &out) const;

    /**
     * @brief Pairs a fresh batch with a stable external voltage reference.
     * | Associa um novo lote a uma tensão externa de referência estável.
     * @param referenceMv Known voltage at the pin in millivolts, from 150 to 2450 inclusive.
     * | Tensão conhecida no pino em milivolts, de 150 a 2450 inclusive.
     * @param out On success, receives the driver voltage before user correction and the supplied reference.
     * | Em caso de sucesso, recebe a tensão do driver antes da correção do usuário e a referência informada.
     * @return true on success. Clipping, errors or out-of-range voltages return false and leave out unchanged.
     * | Retorna true em caso de sucesso. Em caso de recorte, erro ou tensão fora da faixa, retorna false e preserva out.
     * @note The previous adjustment stays unchanged. Its limits do not restrict the new point.
     * | O ajuste anterior permanece intacto. Os limites desse ajuste não restringem o novo ponto.
     */
    bool capturePoint(uint16_t referenceMv, Point &out) const;

    /**
     * @brief Copies two calibration points into the object for linear interpolation.
     * | Copia dois pontos de calibração para o objeto e usa interpolação linear entre eles.
     * @param low Pair of driver and reference voltages at the lower level, both from 0 to 3300 mV.
     * | Par de tensões do driver e de referência no patamar inferior, ambas de 0 a 3300 mV.
     * @param high Upper pair. Each voltage must exceed its counterpart in low and be at most 3300 mV.
     * | Par superior. Cada tensão deve superar a correspondente em low e ser de no máximo 3300 mV.
     * @return true if the adjustment was installed. On failure, returns false and keeps the previous adjustment.
     * | Retorna true se o ajuste foi aplicado. Em caso de falha, retorna false e mantém o ajuste anterior.
     * @note Outside the measured interval, readDetails() sets OUTSIDE_CAL and leaves milliVolts at INVALID.
     * | Fora do intervalo medido, readDetails() sinaliza OUTSIDE_CAL e mantém milliVolts em INVALID.
     */
    bool setCalibration(Point low, Point high);

    /**
     * @brief Applies linear interpolation between adjacent points of a calibration table.
     * | Aplica interpolação linear entre os pontos vizinhos de uma tabela de calibração.
     * @param points Pairs ordered strictly upward in both columns. Each voltage must be from 0 to 3300 mV.
     * | Pares em ordem estritamente crescente nas duas colunas. Cada tensão deve estar entre 0 e 3300 mV.
     * @param count Number of points in the table, from 2 to 255.
     * | Quantidade de pontos da tabela, de 2 a 255.
     * @return true if accepted. A missing or invalid table returns false and preserves the previous adjustment.
     * | Retorna true se a tabela for aceita. Se a tabela faltar ou for inválida, retorna false e mantém o ajuste anterior.
     * @warning Two points are copied. For three or more, keep the table alive and unchanged while in use. Prefer static const.
     * | Dois pontos são copiados. Para três ou mais, mantenha a tabela viva e imutável enquanto estiver em uso. Prefira static const.
     * @note There is no extrapolation. Outside the curve, readDetails() sets OUTSIDE_CAL and leaves milliVolts at INVALID.
     * | Não há extrapolação. Fora da curva, readDetails() sinaliza OUTSIDE_CAL e mantém milliVolts em INVALID.
     */
    bool setCalibration(const Point *points, size_t count);

    /**
     * @brief Checks for an optional user adjustment.
     * | Verifica se há um ajuste opcional do usuário.
     * @return true if a calibration pair or table is active.
     * | Retorna true se um par de pontos ou uma tabela de calibração estiver ativo.
     * @note See usesFactoryCalibration() to check the source of the driver's conversion.
     * | Consulte usesFactoryCalibration() para saber se o driver usa a calibração de fábrica.
     */
    bool hasCalibration() const { return pointCount_ != 0; }

    /**
     * @brief Removes the user adjustment and releases any reference to an external table.
     * | Remove o ajuste do usuário e desfaz a referência a uma eventual tabela externa.
     * @note The pin settings, filter and driver conversion remain active after a successful begin().
     * | Após um begin() válido, a configuração do pino, o filtro e a conversão do driver continuam ativos.
     */
    void clearCalibration();

private:
    // pointCount_ selects the table pointer or the two local points. A copy owns its own pair.
    // | pointCount_ seleciona o ponteiro ou os dois pontos locais. Uma cópia tem seu próprio par.
    union {
        const Point *table_;
        Point pair_[2];
    };
    uint8_t pin_, samples_, pointCount_;
    Filter filter_;

    Reading acquire() const;
    Reading acquireMedian() const;
    Reading capture(Accumulator &state, bool single, uint16_t *lower) const;
    Reading convert(Reading value) const;
    uint16_t correct(uint16_t mv) const;
};

// Typed constants keep the short Arduino spelling. | Constantes tipadas para uso direto no sketch.
constexpr ES_Analog::Filter ADC_MEAN = ES_Analog::MEAN;
constexpr ES_Analog::Filter ADC_TRIMMED = ES_Analog::TRIMMED;
constexpr ES_Analog::Filter ADC_MEDIAN = ES_Analog::MEDIAN;
