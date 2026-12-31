#pragma once
enum adc_bitwidth_t { ADC_BITWIDTH_12=12 };
enum adc_cali_line_fitting_efuse_val_t { FUSE, ADC_CALI_LINE_FITTING_EFUSE_VAL_DEFAULT_VREF };
struct adc_cali_line_fitting_config_t {adc_unit_t unit_id; adc_atten_t atten; adc_bitwidth_t bitwidth; uint32_t default_vref;};
inline int adc_cali_scheme_line_fitting_check_efuse(adc_cali_line_fitting_efuse_val_t *out) {
    *out=mode==2?ADC_CALI_LINE_FITTING_EFUSE_VAL_DEFAULT_VREF:FUSE;
    return ESP_OK;
}
inline int adc_cali_create_scheme_line_fitting(adc_cali_line_fitting_config_t *cfg,adc_cali_handle_t *out) {
    ++initCalls;
    if(mode==1||cfg->unit_id!=ADC_UNIT_1||cfg->atten!=ATTEN_MAX||cfg->bitwidth!=ADC_BITWIDTH_12||cfg->default_vref!=1100)return 1;
    *out=&initCalls;
    return ESP_OK;
}

