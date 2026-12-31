#pragma once
using adc_cali_handle_t=void*;
constexpr int ESP_OK=0;
inline int adc_cali_raw_to_voltage(adc_cali_handle_t cal,int x,int *out) {
    if(!cal || mode==3) return 1;
    *out=convert(x);return ESP_OK;
}

