#pragma once

#include <stddef.h>
#include "../../core/InputMapping.h"
#include "../../core/InputState.h"

namespace esjoy {
namespace tcqi {

constexpr char kBluetoothName[] = "TCQI";

// The CP14.1 mapping uses the ring on the left and the separate button on the right.
// Both physical buttons send Enter. The BLE host supplies the report ID at byte 0.
struct KeyReport {
    enum Key : uint8_t {
        None = 0,
        Up = input::kUp,
        Down = input::kDown,
        Left = input::kLeft,
        Right = input::kRight,
        Enter = 16
    };
    uint8_t current = 0, pressed = 0, released = 0;

    static Key decodeKey(uint8_t code) {
        switch (code) {
            case 0x4F:
                return Up;
            case 0x50:
                return Down;
            case 0x52:
                return Left;
            case 0x51:
                return Right;
            case 0x28:
                return Enter;
            default:
                return None;
        }
    }

    void reset() { current = pressed = released = 0; }
    void clearEdges() { pressed = released = 0; }

    bool receive(const uint8_t* p, size_t n) {
        clearEdges();
        if (!p || n != 9 || p[0] != 2 || p[1] != 0 || p[2] != 0) return false;
        uint8_t keys = 0;
        for (size_t i = 3; i < n; ++i) {
            if (!p[i]) continue;
            const Key key = decodeKey(p[i]);
            if (key == None) return false;
            keys |= key;
        }
        pressed = keys & ~current;
        released = current & ~keys;
        current = keys;
        return true;
    }
};

inline bool decodeInput(const uint8_t* p, size_t n, InputState& current) {
    KeyReport report;
    if (!report.receive(p, n)) return false;
    InputState next;
    next.model = Model::TCQI;
    next.confirmed = true;
    next.directions = report.current & 15;
    if (report.current & KeyReport::Enter) next.buttons = input::kBottomButton;
    next.x = input::digitalAxis(next.directions & input::kLeft, next.directions & input::kRight);
    next.y = input::digitalAxis(next.directions & input::kUp, next.directions & input::kDown);
    current = next;
    return true;
}

} // namespace tcqi
} // namespace esjoy
