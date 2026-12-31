#pragma once

#include <stddef.h>
#include <stdint.h>

namespace esjoy {

// Raw X, Y and Z counts in the controller's coordinate system. Scale, bias
// and orientation can vary between models. No conversion to g or degrees/s.
class Motion {
public:
    int16_t accel[3]{};
    int16_t gyro[3]{};

    // A full report carries these fields even if the controller leaves them
    // constant. Check for a response to movement to verify the sensors.
    bool available() const { return samples_ != 0; }
    uint32_t samples() const { return samples_; }
    void reset() { *this = Motion{}; }

    // Input starts at the report ID, after the Bluetooth HID 0xA1 prefix.
    // True means a new sample, including repeated values at rest.
    bool decode(const uint8_t* report, size_t length) {
        if (!report) return false;
        if (length == 10 && report[0] == 0x01) {
            reset(); // Simple reports have no motion fields.
            return false;
        }
        if (length != 78 || report[0] != 0x11 || !(report[1] & 0x80)) return false;
        for (unsigned i = 0; i < 3; ++i) {
            gyro[i] = readAxis(report + 15 + 2 * i);
            accel[i] = readAxis(report + 21 + 2 * i);
        }
        if (++samples_ == 0) ++samples_; // Reserve zero for unavailable data.
        return true;
    }

private:
    uint32_t samples_ = 0;

    static int16_t readAxis(const uint8_t* p) {
        const int32_t word = int32_t(p[0]) | (int32_t(p[1]) << 8);
        return int16_t(word < 32768 ? word : word - 65536);
    }
};

} // namespace esjoy
