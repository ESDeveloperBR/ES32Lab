#pragma once

// Only the original ESP32 has both radios required by this implementation.
// | Protege os demais sketches da ES32Lab quando o alvo não oferece os dois protocolos.
#if defined(ARDUINO_ARCH_ESP32)
#include <sdkconfig.h>
#include <esp_idf_version.h>
#if defined(CONFIG_IDF_TARGET_ESP32) && CONFIG_IDF_TARGET_ESP32 && \
    ((ESP_IDF_VERSION_MAJOR == 4 && ESP_IDF_VERSION_MINOR == 4) || \
     (ESP_IDF_VERSION_MAJOR == 5 && ESP_IDF_VERSION_MINOR >= 1))
#define ES32LAB_HAS_JOYSTICK 1
#else
#define ES32LAB_HAS_JOYSTICK 0
#endif
#elif !defined(ARDUINO)
// The host simulator supplies its own Bluetooth API.
// | O simulador fornece sua própria interface Bluetooth.
#define ES32LAB_HAS_JOYSTICK 1
#else
#define ES32LAB_HAS_JOYSTICK 0
#endif
