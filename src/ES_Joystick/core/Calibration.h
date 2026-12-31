#pragma once

#include <stdint.h>
#include "InputMapping.h"
#include "InputState.h"

namespace esjoy {

struct AxisCalibration {
    uint8_t minimum = 0, center = 128, maximum = 255, deadZone = 8;

    bool valid() const {
        // Leave at least 16 usable steps on each side of the neutral interval.
        return lower() - minimum >= 16 && maximum - upper() >= 16;
    }

    int16_t normalize(uint8_t value) const {
        if (!valid()) return 0;
        if (value <= minimum) return -512;
        if (value >= maximum) return 511;
        if (value < lower()) {
            const int span = lower() - minimum;
            return int16_t(-((lower() - value) * 512L + span / 2) / span);
        }
        if (value > upper()) {
            const int span = maximum - upper();
            return int16_t(((value - upper()) * 511L + span / 2) / span);
        }
        return 0;
    }

private:
    // Preserve the original inclusive 120..135 dead zone. Zero keeps only center.
    int lower() const { return int(center) - deadZone; }
    int upper() const { return int(center) + (deadZone ? deadZone - 1 : 0); }
};

struct RawAxes {
    uint8_t x = 128, y = 128, rx = 128, ry = 128;
    uint8_t hat = 15, count = 0; // 0 digital, 2 left stick, 4 both sticks
};

struct Calibration {
    AxisCalibration x, y, rx, ry;
    uint8_t face[4] = {1, 2, 3, 4}; // Destination button for each physical B1..B4.

    bool valid() const {
        if (!x.valid() || !y.valid() || !rx.valid() || !ry.valid()) return false;
        unsigned seen = 0;
        for (uint8_t button : face) {
            if (button < 1 || button > 4) return false;
            seen |= 1u << (button - 1);
        }
        return seen == 15;
    }

    bool swapButtons(uint8_t first, uint8_t second) {
        if (first < 1 || first > 4 || second < 1 || second > 4) return false;
        const uint8_t temp = face[first - 1];
        face[first - 1] = face[second - 1];
        face[second - 1] = temp;
        return true;
    }

    // Apply once to a copy of the decoded report. MINI KEY retains some
    // physical button bits across reports and must keep its decoder state intact.
    void apply(InputState& state, const RawAxes& raw) const {
        if ((state.model != Model::PS4 && state.model != Model::MINI) || !valid()) return;
        const uint16_t physical = state.buttons;
        state.buttons &= 0xFFF0u;
        for (unsigned i = 0; i < 4; ++i)
            if (physical & (1u << i)) state.buttons |= 1u << (face[i] - 1);

        if (raw.count != 2 && raw.count != 4) return;
        state.x = x.normalize(raw.x);
        state.y = y.normalize(raw.y);
        if (raw.count == 4) {
            state.rx = rx.normalize(raw.rx);
            state.ry = ry.normalize(raw.ry);
        }
        if (raw.hat < 8) {
            state.directions = input::directions(raw.hat, 128, 128);
            return;
        }
        // With factory calibration, 72 maps to -205 and 184 to 209.
        state.directions = 0;
        if (state.x < -205) state.directions |= input::kLeft;
        if (state.x > 209) state.directions |= input::kRight;
        if (state.y < -205) state.directions |= input::kUp;
        if (state.y > 209) state.directions |= input::kDown;
    }
};

// Collect neutral reports first, then sweep each stick to its limits.
// One neutral sample is enough for remotes that report only changes.
class CalibrationSampler {
public:
    void reset() { *this = CalibrationSampler{}; }
    bool hasCenter() const { return samples_ != 0 && !failed_; }

    bool addCenter(const RawAxes& raw) {
        if (failed_ || ranging_ || samples_ == UINT16_MAX) return false;
        if (raw.count != 2 && raw.count != 4) return false;
        if (samples_ && raw.count != count_) return false;
        count_ = raw.count;
        const uint8_t value[] = {raw.x, raw.y, raw.rx, raw.ry};
        for (unsigned i = 0; i < count_; ++i) {
            if (!axes_[i].addCenter(value[i])) {
                failed_ = true; // Discard the entire noisy capture until reset().
                return false;
            }
        }
        ++samples_;
        return true;
    }

    bool addRange(const RawAxes& raw) {
        if (!hasCenter() || raw.count != count_) return false;
        const uint8_t value[] = {raw.x, raw.y, raw.rx, raw.ry};
        for (unsigned i = 0; i < count_; ++i) axes_[i].addRange(value[i]);
        ranging_ = true;
        return true;
    }

    bool finish(Calibration& output) const {
        if (!hasCenter() || !ranging_) return false;
        Calibration candidate = output; // Preserve button mapping and any unused axes.
        AxisCalibration* dest[] = {&candidate.x, &candidate.y, &candidate.rx, &candidate.ry};
        for (unsigned i = 0; i < count_; ++i)
            if (!axes_[i].finish(samples_, *dest[i])) return false;
        if (!candidate.valid()) return false;
        output = candidate;
        return true;
    }

private:
    struct Samples {
        uint32_t sum = 0;
        uint8_t low = 255, high = 0, minimum = 255, maximum = 0;

        bool addCenter(uint8_t value) {
            if (value < 96 || value > 160) return false;
            if (value < low) low = value;
            if (value > high) high = value;
            sum += value;
            return high - low <= 16;
        }

        void addRange(uint8_t value) {
            if (value < minimum) minimum = value;
            if (value > maximum) maximum = value;
        }

        bool finish(uint16_t samples, AxisCalibration& axis) const {
            const int center = int((sum + samples / 2) / samples);
            if (center - minimum < 48 || maximum - center < 48) return false;
            axis.minimum = minimum;
            axis.center = uint8_t(center);
            axis.maximum = maximum;
            // Include both extrema of the neutral samples in the dead zone.
            int zone = 8;
            if (center - low > zone) zone = center - low;
            if (high - center + 1 > zone) zone = high - center + 1;
            axis.deadZone = uint8_t(zone);
            return true;
        }
    };

    Samples axes_[4];
    uint16_t samples_ = 0;
    uint8_t count_ = 0;
    bool failed_ = false, ranging_ = false;
};

} // namespace esjoy
