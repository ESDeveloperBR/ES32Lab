#pragma once

#include <stdint.h>

namespace esjoy {

// Model numbers are also stored in the persistent device registry.
enum class Model : uint8_t { AUTO = 0, MINI = 1, PS4 = 2, TCQI = 3 };
enum class Mode : uint8_t { UNKNOWN = 0, GAME = 1, KEY = 2 };

struct InputState {
    Model model = Model::AUTO;
    Mode mode = Mode::UNKNOWN;
    bool confirmed = false;
    uint8_t directions = 0;
    uint16_t buttons = 0;
    int16_t x = 0, y = 0, rx = 0, ry = 0;
    uint8_t l2 = 0, r2 = 0;

    bool differs(const InputState& other) const {
        return model != other.model || mode != other.mode || confirmed != other.confirmed ||
               directions != other.directions || buttons != other.buttons || x != other.x ||
               y != other.y || rx != other.rx || ry != other.ry || l2 != other.l2 || r2 != other.r2;
    }
};

} // namespace esjoy
