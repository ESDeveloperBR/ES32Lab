#pragma once

#include <stdint.h>

namespace esjoy {

// Each player slot has one color shared by the display and the controller.
struct PlayerColor {
    uint8_t r, g, b;

    static PlayerColor defaultFor(uint8_t player) {
        const uint16_t value = player == 1   ? 0xFFC2
                               : player == 2 ? 0x465F
                               : player == 3 ? 0x17E6
                               : player == 4 ? 0xC23F
                                             : 0;
        const unsigned red = value >> 11, green = (value >> 5) & 63, blue = value & 31;
        return {uint8_t((red << 3) | (red >> 2)), uint8_t((green << 2) | (green >> 4)),
                uint8_t((blue << 3) | (blue >> 2))};
    }

    uint16_t rgb565() const { return uint16_t(((r & 0xF8u) << 8) | ((g & 0xFCu) << 3) | (b >> 3)); }

    // The ES32Lab display used for the tests swaps the red and blue channels.
    uint16_t bgr565() const { return PlayerColor{b, g, r}.rgb565(); }
};

} // namespace esjoy
