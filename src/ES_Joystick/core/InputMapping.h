#pragma once

#include <stdint.h>

namespace esjoy {
namespace input {

// Direction and button bits are independent. Face buttons follow physical position.
enum : uint8_t { kUp = 1, kDown = 2, kLeft = 4, kRight = 8 };
enum : uint16_t { kBottomButton = 1, kRightButton = 2, kLeftButton = 4, kTopButton = 8, kStart = 16 };

// The center dead zone filters idle jitter. Positive Y points down.
inline int16_t normalizeAxis(int value) {
    if (value < 120) return int16_t(-((120 - value) * 512 + 60) / 120);
    if (value > 135) return int16_t(((value - 135) * 511 + 60) / 120);
    return 0;
}

inline int16_t digitalAxis(bool negative, bool positive) {
    if (negative == positive) return 0;
    return negative ? -512 : 511;
}

// An active D-pad takes precedence over the left stick.
inline uint8_t directions(uint8_t hat, int x, int y) {
    static const uint8_t positions[8] = {kUp,   kUp | kRight,  kRight, kRight | kDown,
                                         kDown, kDown | kLeft, kLeft,  kLeft | kUp};
    if (hat < 8) return positions[hat];
    uint8_t bits = 0;
    if (x < 72) bits |= kLeft;
    if (x > 184) bits |= kRight;
    if (y < 72) bits |= kUp;
    if (y > 184) bits |= kDown;
    return bits;
}

} // namespace input
} // namespace esjoy
