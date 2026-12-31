#pragma once

#include <stddef.h>
#include <string.h>
#include "../../core/InputMapping.h"
#include "../../core/InputState.h"

namespace esjoy {
namespace mocute032 {

constexpr char kBluetoothName[] = "MOCUTE-032";

// Keep the switch sequence and debounce timer local to each connection.
class Input {
public:
    static bool matches(const uint8_t* p, size_t n) {
        // The B43 has two centered auxiliary axes and zeroed reserved bytes.
        return p && n == 9 && p[0] == 4 && (p[3] == 127 || p[3] == 128) &&
               (p[4] == 127 || p[4] == 128) && ((p[5] & 15) < 8 || (p[5] & 15) == 15) &&
               !(p[6] & 0xF7) && !p[7] && !p[8];
    }

    bool receive(const uint8_t* p, size_t n, uint32_t elapsedMs, InputState& current) {
        if (!p || !n) return false;
        const bool game = p[0] == 4 && n == 9;
        const bool keys = (p[0] == 1 && n == 9) || (p[0] == 3 && n == 5);
        debounceMs_ = elapsedMs >= debounceMs_ ? 0 : debounceMs_ - elapsedMs;
        if (!game && !keys) {
            neutralSeen_ = false;
            return false;
        }

        // The B43 switch repeats the neutral report followed by 0xB8.
        // Confirm the inferred mode only after receiving actual input.
        static const uint8_t neutral[] = {4, 127, 128, 127, 128, 15, 0, 0, 0};
        static const uint8_t toggle[] = {3, 0xB8, 0, 0, 0};
        const bool pulse =
            neutralSeen_ && elapsedMs <= 100 && n == sizeof(toggle) && !memcmp(p, toggle, n);
        neutralSeen_ = game && !memcmp(p, neutral, n);
        current.model = Model::MINI;
        if (pulse) {
            if (!debounceMs_) {
                const Mode previous = current.mode;
                current = InputState{};
                current.model = Model::MINI;
                if (previous == Mode::GAME) current.mode = Mode::KEY;
                if (previous == Mode::KEY) current.mode = Mode::GAME;
            }
            debounceMs_ = 1350;
            return true;
        }

        const Mode source = game ? Mode::GAME : Mode::KEY;
        InputState next = current.mode == source ? current : InputState{};
        next.model = Model::MINI;
        if (game) {
            next.x = input::normalizeAxis(p[1]);
            next.y = input::normalizeAxis(p[2]);
            next.directions = input::directions(p[5] & 15, p[1], p[2]);
            next.buttons = p[5] >> 4; // X, A, iOS, Triangle in bit order
            if (p[6] & 8) next.buttons |= input::kStart;
        } else {
            decodeKeys(p, next);
        }
        if (next.directions || next.buttons || next.x || next.y) {
            next.mode = source;
            next.confirmed = true;
            debounceMs_ = 0;
        }
        if (next.mode == source) current = next;
        return true;
    }

private:
    bool neutralSeen_ = false;
    uint32_t debounceMs_ = 0;

    static void decodeKeys(const uint8_t* p, InputState& next) {
        // In KEY mode Enter and media controls have independent release reports.
        if (p[0] == 1) {
            next.buttons &= ~input::kRightButton;
            for (unsigned i = 1; i < 9; ++i)
                if (p[i] == 0x28) next.buttons |= input::kRightButton;
        } else {
            next.directions = 0;
            next.buttons &= input::kRightButton;
            for (unsigned i = 1; i <= 3; i += 2) {
                switch (p[i] | (uint16_t(p[i + 1]) << 8)) {
                    case 0xB5:
                        next.directions |= input::kUp;
                        break;
                    case 0xB6:
                        next.directions |= input::kDown;
                        break;
                    case 0xB3:
                        next.directions |= input::kLeft;
                        break;
                    case 0xB4:
                        next.directions |= input::kRight;
                        break;
                    case 0xEA:
                        next.buttons |= input::kBottomButton;
                        break;
                    case 0xE9:
                        next.buttons |= input::kLeftButton;
                        break;
                    case 0x224:
                        next.buttons |= input::kTopButton;
                        break;
                    case 0xCD:
                        next.buttons |= input::kStart;
                        break;
                }
            }
        }
        next.x = input::digitalAxis(next.directions & input::kLeft, next.directions & input::kRight);
        next.y = input::digitalAxis(next.directions & input::kUp, next.directions & input::kDown);
    }
};

} // namespace mocute032
} // namespace esjoy
