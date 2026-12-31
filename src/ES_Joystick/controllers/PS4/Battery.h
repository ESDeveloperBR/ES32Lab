#pragma once

#include <stdint.h>

namespace esjoy {
namespace ps4 {

struct Battery {
    int8_t percent = -1; // Estimated midpoint of the reported range, or unavailable.
    bool cableConnected = false;
    bool charging = false;
    bool full = false;

    bool available() const { return percent >= 0; }
};

// Status byte 0 of a DualShock 4 extended report. Bits 5 and 6 describe
// the headset. A missing sample is distinct from the lowest battery range.
constexpr uint8_t kNoBatteryReport = 0xFF;
inline Battery decodeBattery(uint8_t status) {
    Battery b;
    if (status == kNoBatteryReport) return b;
    b.cableConnected = (status & 0x10) != 0;
    const uint8_t level = status & 0x0F;
    if (level <= 10) {
        b.percent = level == 10 ? 100 : int8_t(level * 10 + 5);
        b.charging = b.cableConnected;
    } else if (level == 11 && b.cableConnected) {
        b.percent = 100;
        b.full = true;
    }
    // Reserved codes and charging errors do not convey a usable percentage.
    return b;
}

} // namespace ps4
} // namespace esjoy
