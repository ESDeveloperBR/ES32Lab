#pragma once
#include "LightBar.h"

namespace esjoy {
namespace ps4 {

// A control packet opens/closes the speaker. Each data packet carries two
// 112-byte SBC frames and a fresh snapshot of the same player's outputs.
inline size_t buildSpeakerReport(const OutputFrame& frame, bool enable, const uint8_t* frames,
                                 uint16_t sequence, uint8_t* p, size_t capacity) {
    const size_t size = frames ? 335 : 79;
    if (!p || capacity < size || (frames && !enable)) return 0;
    memset(p, 0, size);
    p[0] = 0xA2;
    p[1] = frames ? 0x15 : 0x11;
    p[2] = 0xC8;
    p[3] = frames ? 0xA8 : (enable ? 0xA0 : 0);
    p[4] = frame.light ? 0xF3 : 0xF1;
    p[7] = frame.right;
    p[8] = frame.left;
    p[9] = frame.color.r;
    p[10] = frame.color.g;
    p[11] = frame.color.b;
    if (enable) p[25] = 42; // Speaker level from the game prototype. Headphone levels stay zero.
    if (frames) {
        p[79] = uint8_t(sequence);
        p[80] = uint8_t(sequence >> 8);
        p[81] = 0x02; // Internal speaker only
        memcpy(p + 82, frames, 224);
    }
    finishReport(p, size);
    return size;
}

} // namespace ps4
} // namespace esjoy
