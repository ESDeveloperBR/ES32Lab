#pragma once
#include <stdint.h>
#include <stddef.h>
#define CONFIG_IDF_TARGET_ESP32 1
enum adc_attenuation_t { ADC_11db=3 };
uint16_t analogRead(uint8_t pin);
void analogSetPinAttenuation(uint8_t pin, adc_attenuation_t atten);
enum adc_atten_t { ATTEN_MAX=3 };
enum adc_unit_t { ADC_UNIT_1 };
extern int mode, initCalls, conversionCalls;
unsigned convert(unsigned x);

