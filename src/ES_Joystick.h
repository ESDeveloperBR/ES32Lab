#pragma once
// Compatibility with sketches that included the standalone header.
// | Compatibilidade com programas que usavam a biblioteca independente.
#include "ES32Lab.h"
#if !ES32LAB_HAS_JOYSTICK
#error "ES_Joystick requires the original ESP32 with ESP-IDF 4.4 or 5.1 to 5.x."
#endif
