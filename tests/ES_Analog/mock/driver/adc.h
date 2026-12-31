#pragma once
enum adc1_channel_t { ADC1_CHANNEL_0=0, ADC1_CHANNEL_7=7, ADC1_CHANNEL_MAX=8 };
int adc1_get_raw(adc1_channel_t channel);
int digitalPinToAnalogChannel(uint8_t pin);

