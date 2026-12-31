#pragma once

#include <stddef.h>
#include <stdint.h>

namespace esjoy {
namespace ps4 {

// Extract a relative activity level directly from mono SBC/mSBC scale factors.
// No PCM decoding, buffering or retention of the headset's audio.
class MicrophoneMeter {
public:
    // The Bluetooth CRC covers the HID prefix (0xA1) and the entire report.
    // Including the little-endian CRC in the calculation yields a fixed residue.
    static bool validPacket(const uint8_t* hid, size_t length) {
        if (!hid || length < 11 || length > 548 || hid[0] != 0xA1) return false;
        uint32_t crc = 0xFFFFFFFFu;
        for (size_t i = 0; i < length; ++i) {
            crc ^= hid[i];
            for (unsigned bit = 0; bit < 8; ++bit)
                crc = (crc >> 1) ^ ((crc & 1u) ? 0xEDB88320u : 0u);
        }
        return ~crc == 0x2144DF1Cu;
    }

    // Pass the verified report without the HID prefix, including its four CRC bytes.
    // Zero valid frames means no measurement, even though level is also reset to zero.
    static unsigned measure(const uint8_t* report, size_t length, uint8_t& level) {
        level = 0;
        if (!report || length < 10 || length > 547 || report[0] < 0x11 || report[0] > 0x19 ||
            !(report[2] & 0x80))
            return 0;
        const bool hasState = report[1] & 0x80;
        // Some controllers keep the audio flag set in state-only reports.
        if (hasState && length <= 78) return 0;
        unsigned peak = 0;
        const size_t end = length - 4;
        unsigned count = scan(report, end, hasState ? 78 : 3, peak);
        if (!count) count = scan(report, end, hasState ? 3 : 78, peak);
        level = uint8_t((peak * 100u + 7u) / 15u);
        return count;
    }

private:
    // Mono frame CRC-8 covers the header and scale factors, excluding sync and CRC.
    static bool validHeader(const uint8_t* frame, unsigned header) {
        uint8_t crc = 0x0F;
        for (unsigned i = 1; i < header; ++i) {
            if (i == 3) continue;
            crc ^= frame[i];
            for (unsigned bit = 0; bit < 8; ++bit)
                crc = uint8_t((crc << 1) ^ ((crc & 0x80) ? 0x1D : 0));
        }
        return crc == frame[3];
    }

    static size_t frameSize(const uint8_t* frame, size_t available, unsigned& peak) {
        if (available < 4) return 0;
        unsigned bands = 8;
        size_t size = 57; // mSBC, mono, 120 samples
        if (frame[0] == 0x9C) {
            if (frame[1] & 0x0C) return 0; // SBC must be mono.
            bands = (frame[1] & 1) ? 8 : 4;
            const unsigned blocks = 4u * (1u + ((frame[1] >> 4) & 3u));
            if (frame[2] < 2 || frame[2] > 16u * bands) return 0;
            size = 4 + bands / 2 + (blocks * frame[2] + 7) / 8;
        } else if (frame[0] != 0xAD) {
            return 0;
        }
        const unsigned header = 4 + bands / 2;
        if (size > available || !validHeader(frame, header)) return 0;
        for (unsigned i = 4; i < header; ++i) {
            const unsigned high = frame[i] >> 4, low = frame[i] & 15u;
            if (high > peak) peak = high;
            if (low > peak) peak = low;
        }
        return size;
    }

    static unsigned scan(const uint8_t* report, size_t end, size_t start, unsigned& peak) {
        if (start + 3 > end) return 0;
        const uint8_t target = report[start + 2]; // Follows the sequence number.
        // Some variants encode a frame count here. Accept larger groups only when
        // the report ID, block length and 36-byte mono profile agree.
        const size_t expected = report[0] == 0x19 ? 547 : 78 + (report[0] - 0x11) * 64;
        const size_t blocks = (36u * target + 7u + 63u) / 64u;
        const bool group = start == 78 && target >= 4 && target <= 12 && !(target & 1) &&
                           report[0] == 0x11 + blocks && end >= start + 3 + 36u * target &&
                           report[start + 3] == 0x9C && report[start + 4] == 0x31 &&
                           report[start + 5] == 0x0E;
        const bool alternate = (target == 2 || group) && end + 4 == expected;
        if (target != 1 && target != 3 && !alternate) return 0;
        unsigned count = 0;
        for (size_t i = start + 3; i < end;) {
            const size_t size = frameSize(report + i, end - i, peak);
            if (size) ++count;
            i += size ? size : 1; // Tolerate padding and skip damaged frames.
        }
        return count;
    }
};

} // namespace ps4
} // namespace esjoy
