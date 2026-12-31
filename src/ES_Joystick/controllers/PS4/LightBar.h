#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "../../core/PlayerColor.h"

namespace esjoy {
namespace ps4 {

// A frame belongs to one PS4 session. Motor order on the wire is right, left.
struct OutputFrame {
    PlayerColor color{};
    uint8_t format = 0;
    bool light = false;
    uint8_t left = 0, right = 0;
};

inline void finishReport(uint8_t* p, size_t length) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < length - 4; ++i) {
        crc ^= p[i];
        for (unsigned k = 0; k < 8; ++k)
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xEDB88320u : 0u);
    }
    crc = ~crc;
    for (unsigned i = 0; i < 4; ++i)
        p[(length - 4) + i] = uint8_t(crc >> (8 * i));
}

// Formats 1 through 3 preserve the alternative layouts of the RGB experiments.
inline size_t buildOutputReport(const OutputFrame& frame, uint8_t* p, size_t capacity) {
    const auto& color = frame.color;
    const uint8_t format = frame.format;
    const size_t length = format == 3 ? 33u : 79u;
    if (!p || capacity < length || format > 3) return 0;
    memset(p, 0, length);
    if (format == 3) {
        p[0] = 0xA2;
        p[1] = 0x05;
        p[2] = 0x07;
        p[5] = frame.right;
        p[6] = frame.left;
        p[7] = color.r;
        p[8] = color.g;
        p[9] = color.b;
        return length;
    }

    p[0] = 0xA2;
    p[1] = 0x11;
    p[7] = frame.right;
    p[8] = frame.left;
    p[9] = color.r;
    p[10] = color.g;
    p[11] = color.b;
    if (format == 2) {
        p[0] = 0x52;
        p[2] = 0x80;
        p[4] = 0xFF;
        return length;
    }

    p[2] = format == 1 ? 0xC4 : 0xC8;
    p[4] = frame.light ? (format == 1 ? 0x07 : 0x03) : 0x01;
    finishReport(p, length);
    return length;
}

// Keep the original color-only helper byte-for-byte compatible.
inline size_t buildLightBarReport(const PlayerColor& color, uint8_t* p, size_t capacity,
                                  uint8_t format = 0) {
    OutputFrame frame;
    frame.light = true;
    frame.color = color;
    frame.format = format;
    return buildOutputReport(frame, p, capacity);
}

} // namespace ps4
} // namespace esjoy
