#include <Arduino.h>
#include <ES32Lab.h>
#include "ES_Analog.h"

// Arduino-ESP32 2.x uses the legacy driver. Use -DES_ANALOG_USE_ARDUINO_READ=1 project-wide
// for the Arduino fallback on 2.x. The 3.x core uses adc_cali.
// | O Arduino-ESP32 2.x usa o driver clássico, e o 3.x usa o conversor adc_cali.
// | O caminho alternativo pode ser selecionado no projeto inteiro com
// | -DES_ANALOG_USE_ARDUINO_READ=1 em instalações 2.x.
#if CONFIG_IDF_TARGET_ESP32
#include <esp_arduino_version.h>
#if ESP_ARDUINO_VERSION_MAJOR >= 3
#include <esp_adc/adc_cali.h>
#include <esp_adc/adc_cali_scheme.h>
#else
#include <esp_adc_cal.h>
#if !defined(ES_ANALOG_USE_ARDUINO_READ) || !ES_ANALOG_USE_ARDUINO_READ
#include <driver/adc.h>
#define ES_ANALOG_DIRECT_ADC1
#endif
#endif
#endif

namespace {
constexpr uint16_t kTop = 4095;
constexpr uint16_t kVref = 1100;
constexpr uint16_t kMaxMv = 3300;
// Counts can still vary beyond the characterized voltage range at maximum attenuation.
// | Limites de caracterização na atenuação máxima do ESP32 clássico.
// | Um código ainda pode mudar fora dessa região, mas a incerteza aumenta.
constexpr uint16_t kLowMv = 150;
constexpr uint16_t kHighMv = 2450;

// ADC unit, width and attenuation are shared. Create just one calibration handle on 3.x.
// | Um único perfil é suficiente, pois todas as instâncias usam a mesma unidade,
// | largura e atenuação. O driver 3.x cria seu handle na primeira inicialização.
#if !CONFIG_IDF_TARGET_ESP32
bool initFactory() { return false; }
uint16_t convertRaw(uint16_t) { return ES_Analog::INVALID; }
bool defaultVref = false;
#elif ESP_ARDUINO_VERSION_MAJOR >= 3
adc_cali_handle_t cal = nullptr;
bool defaultVref = false;

bool initFactory() {
    if (cal) return true;
    adc_cali_line_fitting_efuse_val_t source;
    if (adc_cali_scheme_line_fitting_check_efuse(&source) != ESP_OK) return false;
    defaultVref = source == ADC_CALI_LINE_FITTING_EFUSE_VAL_DEFAULT_VREF;
    adc_cali_line_fitting_config_t cfg = {};
    cfg.unit_id = ADC_UNIT_1;
    cfg.atten = static_cast<adc_atten_t>(ADC_11db);
    cfg.bitwidth = ADC_BITWIDTH_12;
    // Use the nominal reference only when no chip data are available.
    // | Esta referência nominal só participa na falta dos parâmetros do chip.
    cfg.default_vref = kVref;
    return adc_cali_create_scheme_line_fitting(&cfg, &cal) == ESP_OK;
}

uint16_t convertRaw(uint16_t raw) {
    int mv = 0;
    if (adc_cali_raw_to_voltage(cal, raw, &mv) != ESP_OK ||
        mv < 0 || mv > kMaxMv) return ES_Analog::INVALID;
    return static_cast<uint16_t>(mv);
}
#else
esp_adc_cal_characteristics_t cal = {};
bool ready = false;
bool defaultVref = false;

bool initFactory() {
    if (ready) return true;
    // Characterize ADC1 once, preferring factory data. Share the result across inputs.
    // | O driver escolhe os dados gravados em fábrica se disponíveis. Fazemos
    // | isso uma vez para o ADC1, sem guardar outra estrutura por canal.
    const auto source = esp_adc_cal_characterize(
        ADC_UNIT_1, static_cast<adc_atten_t>(ADC_11db), ADC_WIDTH_BIT_12, kVref, &cal);
    defaultVref = source == ESP_ADC_CAL_VAL_DEFAULT_VREF;
    ready = defaultVref || source == ESP_ADC_CAL_VAL_EFUSE_TP ||
            source == ESP_ADC_CAL_VAL_EFUSE_VREF;
    return ready;
}

uint16_t convertRaw(uint16_t raw) {
    const uint32_t mv = esp_adc_cal_raw_to_voltage(raw, &cal);
    if (mv > kMaxMv) return ES_Analog::INVALID;
    return static_cast<uint16_t>(mv);
}
#endif
}  // namespace

ES_Analog::ES_Analog(int pin)
    : table_(nullptr), pin_(pin >= 32 && pin <= 39 ? pin : 0),
      samples_(0), pointCount_(0), filter_(MEAN) {}

bool ES_Analog::usesFactoryCalibration() const {
    // Before begin(), the shared state may belong to another input.
    // | Antes de begin(), o estado compartilhado pode pertencer a outro objeto.
    return samples_ != 0 && !defaultVref;
}

bool ES_Analog::begin(size_t samples, Filter filter) {
    samples_ = 0;
    if (!pin_ || samples < 1 || samples > maxSamples ||
        (filter != MEAN && filter != TRIMMED && filter != MEDIAN) || !initFactory()) return false;
    // On 3.x, attach the pin before setting attenuation. Leave the global resolution at 12 bits.
    // | O core 3.x precisa associar o GPIO ao ADC antes de configurar a atenuação.
    // | Só a atenuação deste GPIO é ajustada. Mantemos a resolução padrão de
    // | 12 bits, sem reconfigurar silenciosamente toda a aplicação.
    analogRead(pin_);
    analogSetPinAttenuation(pin_, ADC_11db);
    samples_ = static_cast<uint8_t>(samples);
    filter_ = filter;
    return true;
}

namespace {
// Only ranks up to n/2 can contribute to a median. Keep that prefix sorted.
// | Para obter a mediana basta ordenar e guardar os valores até a posição n/2.
// The next value can only keep or lower the last retained value once full.
// | Depois de preencher essa parte, um novo valor só pode manter ou reduzir o último.
void retainLower(uint16_t *lower, uint8_t seen, uint8_t middle, uint16_t value) {
    uint8_t pos = seen;
    if (pos > middle) {
        if (value >= lower[middle]) return;
        pos = middle;
    }
    while (pos && value < lower[pos - 1]) {
        lower[pos] = lower[pos - 1];
        --pos;
    }
    lower[pos] = value;
}
}  // namespace

ES_Analog::Reading ES_Analog::capture(Accumulator &b, bool single, uint16_t *lower) const {
    Reading r;
    // Never mix channels or configurations in a partial batch.
    // | Um lote parcial só continua com a mesma entrada e filtro.
    if (b.used && (b.pin != pin_ || b.count != samples_ || b.kind != filter_))
        b.used = 0;
    if (!b.used) {
        b.pin = pin_; b.count = samples_; b.kind = filter_;
        b.sum = 0; b.lo = kTop; b.hi = 0;
    }
    if (!samples_) return r;
#ifdef ES_ANALOG_DIRECT_ADC1
    // The 2.x core reconfigures the pin for each analogRead(). Reuse the setup and channel for the whole batch.
    // | O core 2.x repete a configuração do GPIO a cada analogRead. O pino já
    // | foi preparado em begin(), e o número do canal é comum a todo o lote.
    const int channel = digitalPinToAnalogChannel(pin_);
    if (channel < 0 || channel >= ADC1_CHANNEL_MAX) { b.used = 0; return r; }
#endif
    // Even 64 full-scale samples fit in a 32-bit sum. Only the median retains values.
    // | Até 64 amostras de 4095 cabem na soma de 32 bits. Só a mediana guarda valores.
    uint32_t sum = b.sum;
    uint16_t lo = b.lo, hi = b.hi;
    uint8_t n = samples_;
    const uint8_t take = single ? 1 : n;
    for (uint8_t i = 0; i < take; ++i) {
#ifdef ES_ANALOG_DIRECT_ADC1
        const int v = adc1_get_raw(static_cast<adc1_channel_t>(channel));
#else
        const int v = analogRead(pin_);
#endif
        if (v < 0 || v > kTop) { b.used = 0; return r; }
        if (lower) retainLower(lower, b.used + i, n / 2, static_cast<uint16_t>(v));
        else sum += v;
        if (v < lo) lo = v;
        if (v > hi) hi = v;
    }
    // Return between conversions in poll(). Immediate reads already have the entire batch.
    // | Na leitura cooperativa, devolvemos o controle entre as conversões.
    // | O caminho síncrono chega aqui com todo o lote pronto.
    if (single && ++b.used < n) {
        b.sum = sum; b.lo = lo; b.hi = hi;
        return r;
    }
    b.used = 0;
    r.minRaw = lo;
    r.maxRaw = hi;
    r.flags = (!lo || hi == kTop) ? CLIPPED : 0;
    if (lower) {
        // Odd batches use one index twice. For an even batch round a half-count up.
        // | Com n ímpar os dois índices coincidem. Com n par, arredonde meia contagem para cima.
        r.raw = static_cast<uint16_t>((lower[(n - 1) / 2] + lower[n / 2] + 1) / 2);
        return r;
    }
    if (filter_ == TRIMMED && n >= 3) {
        sum -= lo + hi;
        n -= 2;
    }
    // Add half the divisor to round to the nearest integer.
    // | Somar metade do divisor arredonda a média inteira ao valor mais próximo.
    r.raw = static_cast<uint16_t>((sum + n / 2) / n);
    return r;
}

// Keep the 33-value scratch space off the stack of the two mean filters.
// | Reserve espaço temporário para 33 valores na pilha somente ao calcular a mediana.
__attribute__((noinline)) ES_Analog::Reading ES_Analog::acquireMedian() const {
    Accumulator state;
    uint16_t lower[medianCapacity];
    return capture(state, false, lower);
}

ES_Analog::Reading ES_Analog::acquire() const {
    if (filter_ == MEDIAN) return acquireMedian();
    Accumulator state;
    return capture(state, false, nullptr);
}

uint16_t ES_Analog::read() const {
    // Skip voltage conversion when only the count is requested.
    // | Economize a conversão de tensão quando basta a contagem.
    return acquire().raw;
}

ES_Analog::Reading ES_Analog::readDetails() const {
    return convert(acquire());
}

bool ES_Analog::poll(Batch &batch, Reading &out) const {
    const Reading r = capture(batch.state, true, filter_ == MEDIAN ? batch.lower : nullptr);
    if (batch.state.used) return false;
    out = convert(r);
    return true;
}

ES_Analog::Reading ES_Analog::convert(Reading r) const {
    if (r.raw == INVALID) return r;
    if (defaultVref) r.flags |= DEFAULT_VREF;
    // At either endpoint the count is ambiguous. Even zero could map to more than 100 mV.
    // | Nos extremos, o código não identifica uma tensão única. Em especial,
    // | a reta de calibração pode devolver mais de 100 mV para o código zero.
    if (!r.raw || r.raw == kTop) {
        r.flags |= r.raw ? HIGH_RANGE : LOW_RANGE;
        return r;
    }
    // Convert once per batch. Always correct the original value so calibration is never applied twice.
    // | Uma conversão em mV por resultado filtrado. A correção extra sempre
    // | usa este primeiro valor, evitando corrigir duas vezes a mesma medida.
    const uint16_t mv = convertRaw(r.raw);
    if (mv == INVALID) {
        r.flags |= CAL_ERROR;
        return r;
    }
    r.factoryMilliVolts = mv;
    if (mv < kLowMv) r.flags |= LOW_RANGE;
    if (mv > kHighMv) r.flags |= HIGH_RANGE;
    r.milliVolts = pointCount_ ? correct(mv) : mv;
    if (r.milliVolts == INVALID) r.flags |= OUTSIDE_CAL;
    return r;
}

bool ES_Analog::capturePoint(uint16_t referenceMv, Point &out) const {
    if (referenceMv < kLowMv || referenceMv > kHighMv) return false;

    // A previous table may exclude the new reference. Capture the original value even with OUTSIDE_CAL.
    // | A curva antiga pode não cobrir a nova referência. Consulte diretamente
    // | o valor de fábrica: um aviso OUTSIDE_CAL só se refere à curva antiga.
    const Reading r = readDetails();
    if (r.factoryMilliVolts == INVALID || (r.flags & (LOW_RANGE | HIGH_RANGE | CLIPPED)))
        return false;
    out = {r.factoryMilliVolts, referenceMv};
    return true;
}

bool ES_Analog::setCalibration(Point low, Point high) {
    // Validate both columns before replacing a pair. Strict ordering guarantees a nonzero interval.
    // | Só escrevemos depois de validar o par inteiro. As duas coordenadas
    // | crescem juntas e a divisão na interpolação nunca tem largura zero.
    if (low.measuredMv >= high.measuredMv || low.referenceMv >= high.referenceMv ||
        high.measuredMv > kMaxMv || high.referenceMv > kMaxMv) return false;
    pair_[0] = low;
    pair_[1] = high;
    pointCount_ = 2;
    return true;
}

bool ES_Analog::setCalibration(const Point *points, size_t count) {
    if (!points || count < 2 || count > 255) return false;
    if (count == 2) return setCalibration(points[0], points[1]);
    // Long tables can live in flash. Validate all entries before replacing the last valid table.
    // | Tabelas longas podem residir na flash. Validar antes de trocar o
    // | endereço preserva o último ajuste válido se aparecer um erro.
    for (size_t i = 0; i < count; ++i) {
        const Point &p = points[i];
        if (p.measuredMv > kMaxMv || p.referenceMv > kMaxMv) return false;
        if (i && (p.measuredMv <= points[i - 1].measuredMv ||
                  p.referenceMv <= points[i - 1].referenceMv)) return false;
    }
    table_ = points;
    pointCount_ = static_cast<uint8_t>(count);
    return true;
}

void ES_Analog::clearCalibration() {
    table_ = nullptr;
    pointCount_ = 0;
}

uint16_t ES_Analog::correct(uint16_t mv) const {
    const Point *points = pointCount_ == 2 ? pair_ : table_;
    if (mv < points[0].measuredMv || mv > points[pointCount_ - 1].measuredMv)
        return INVALID;
    // Find adjacent points by binary search and interpolate with integer arithmetic.
    // | Busca binária pelo trecho e interpolação inteira com arredondamento.
    uint8_t lo = 0, hi = pointCount_ - 1;
    while (hi - lo > 1) {
        const uint8_t mid = (lo + hi) / 2;
        if (mv <= points[mid].measuredMv) hi = mid;
        else lo = mid;
    }
    const Point &a = points[lo];
    const Point &b = points[hi];
    const uint32_t width = b.measuredMv - a.measuredMv;
    const uint32_t rise = b.referenceMv - a.referenceMv;
    // The product of two values up to 3300 fits in 32 bits. Half the width rounds the result.
    // | Produto máximo de 3300 x 3300 em 32 bits. O termo width / 2 arredonda.
    return a.referenceMv + ((mv - a.measuredMv) * rise + width / 2) / width;
}
