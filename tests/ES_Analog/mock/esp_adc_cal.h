#pragma once
enum adc_bits_width_t { ADC_WIDTH_BIT_12=12 };
struct esp_adc_cal_characteristics_t { int check; };
enum esp_adc_cal_value_t { ESP_ADC_CAL_VAL_EFUSE_TP, ESP_ADC_CAL_VAL_EFUSE_VREF, ESP_ADC_CAL_VAL_DEFAULT_VREF, FAIL };
inline esp_adc_cal_value_t esp_adc_cal_characterize(adc_unit_t unit, adc_atten_t att, adc_bits_width_t bits,
    uint32_t ref, esp_adc_cal_characteristics_t *out) {
    ++initCalls;
    if(mode==1 || unit!=ADC_UNIT_1 || att!=ATTEN_MAX || bits!=ADC_WIDTH_BIT_12 || ref!=1100) return FAIL;
    out->check=1;
    return mode==2?ESP_ADC_CAL_VAL_DEFAULT_VREF:ESP_ADC_CAL_VAL_EFUSE_VREF;
}
inline uint32_t esp_adc_cal_raw_to_voltage(uint32_t x, const esp_adc_cal_characteristics_t *out) {
    return out->check?convert(x):65535;
}

