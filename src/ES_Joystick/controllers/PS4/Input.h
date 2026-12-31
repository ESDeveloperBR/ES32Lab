#pragma once

#include <stddef.h>
#include "../../core/InputMapping.h"
#include "../../core/InputState.h"

namespace esjoy {
namespace ps4 {

constexpr char kBluetoothName[] = "Wireless Controller";

inline bool decodeInput(Model hint, const uint8_t* p, size_t n, InputState& current) {
    if (!p) return false;
    // A short report with ID 0x01 is ambiguous without a known PS4 identity.
    const bool simple = hint == Model::PS4 && n == 10 && p[0] == 1;
    const bool full =
        (hint == Model::PS4 || hint == Model::AUTO) && n == 78 && p[0] == 0x11 && (p[1] & 0x80);
    if (!simple && !full) return false;
    const uint8_t* b = p + (simple ? 1 : 3);
    const uint8_t hat = b[4] & 15;
    if (hat > 8 && hat != 15) return false;

    InputState next;
    next.model = Model::PS4;
    next.confirmed = true;
    next.x = input::normalizeAxis(b[0]);
    next.y = input::normalizeAxis(b[1]);
    next.rx = input::normalizeAxis(b[2]);
    next.ry = input::normalizeAxis(b[3]);
    next.l2 = b[7];
    next.r2 = b[8];
    next.directions = input::directions(hat, b[0], b[1]);
    if (b[4] & 0x10) next.buttons |= input::kLeftButton;   // Square
    if (b[4] & 0x20) next.buttons |= input::kBottomButton; // Cross
    if (b[4] & 0x40) next.buttons |= input::kRightButton;  // Circle
    if (b[4] & 0x80) next.buttons |= input::kTopButton;    // Triangle
    if (b[5] & 0x20) next.buttons |= input::kStart;        // OPTIONS
    next.buttons |= uint16_t(b[5] & 0x1F) << 5;            // L1, R1, L2, R2, SHARE
    next.buttons |= uint16_t(b[5] & 0xC0) << 4;            // L3 and R3
    next.buttons |= uint16_t(b[6] & 0x03) << 12;           // PS and touchpad click
    current = next;
    return true;
}

} // namespace ps4
} // namespace esjoy
