#include "controllers/PS4/ToneSource.h"
#include "controllers/PS4/SbcEncoder.h"
#include <stdio.h>
#include <string.h>

namespace {
using esjoy::ps4::SbcEncoder;
using esjoy::ps4::ToneSource;

bool silent(const int16_t* samples, unsigned count) {
    for (unsigned i = 0; i < count; ++i)
        if (samples[i]) return false;
    return true;
}

// Check the codec configuration and scale factors one bit at a time.
uint8_t crc8(const uint8_t* frame) {
    uint8_t crc = 0x0F;
    for (unsigned i = 1; i < 12; ++i) {
        if (i == 3) continue;
        for (unsigned bit = 128; bit; bit >>= 1) {
            bool feedback = bool(crc & 128) != bool(frame[i] & bit);
            crc = uint8_t(crc << 1);
            if (feedback) crc ^= 0x1D;
        }
    }
    return crc;
}
} // namespace

int main() {
    unsigned total = 0;
#define CHECK(expr)                                                                                \
    do {                                                                                           \
        if (!(expr)) {                                                                             \
            printf("Tone samples failed at line %d\n", __LINE__);                                  \
            return 1;                                                                              \
        }                                                                                          \
        ++total;                                                                                   \
    } while (0)

    ToneSource source;
    int16_t pcm[128];
    const uint16_t frequencies[] = {500, 1000, 1500, 800, 440, 100, 4000};
    for (uint16_t hz : frequencies) {
        const unsigned ms = hz == 100 ? 2000 : 200;
        source.start(hz, ms);
        bool onTime = true;
        int peak = 0, previous = 0, crossings = 0;
        for (unsigned elapsed = 0; elapsed < ms; elapsed += 4) {
            if (!source.active() || !source.render(pcm)) {
                onTime = false;
                break;
            }
            // Carry the last nonzero sign across 4 ms frame boundaries.
            for (int sample : pcm) {
                if (sample > 0 && previous < 0) ++crossings;
                if (sample) previous = sample;
                const int magnitude = sample < 0 ? -sample : sample;
                if (magnitude > peak) peak = magnitude;
            }
        }
        CHECK(onTime && !source.active());
        const int cycles = int(hz * ms / 1000);
        CHECK(crossings >= cycles - 1 && crossings <= cycles + 1);
        CHECK(peak >= 7000 && peak <= 8080);
        memset(pcm, 0x55, sizeof(pcm));
        CHECK(!source.render(pcm) && silent(pcm, 128));
    }

    // Replace a long tone with one complete frame plus 32 samples.
    source.start(440, 1000);
    CHECK(source.render(pcm) && source.active());
    source.start(1000, 5);
    CHECK(source.render(pcm) && source.active() && !silent(pcm, 128));
    memset(pcm, 0x55, sizeof(pcm));
    CHECK(source.render(pcm) && !source.active());
    CHECK(!silent(pcm, 32) && silent(pcm + 32, 96));
    source.start(1000, 1);
    CHECK(source.render(pcm) && !source.active() && !silent(pcm, 32) && silent(pcm + 32, 96));
    source.start(800, 1800);
    CHECK(source.render(pcm) && source.active());
    source.stop();
    CHECK(!source.active() && !source.render(pcm) && silent(pcm, 128));

    // Different fill patterns expose unwritten bytes when replaying after reset.
    SbcEncoder encoder;
    uint8_t guarded[114], next[112];
    memset(guarded, 0xA5, sizeof(guarded));
    uint8_t* frame = guarded + 1;
    source.start(1000, 200);
    CHECK(source.render(pcm));
    encoder.reset();
    encoder.encode(pcm, frame);
    CHECK(guarded[0] == 0xA5 && guarded[113] == 0xA5);
    CHECK(frame[0] == 0x9C && frame[1] == 0x79 && frame[2] == 0x32);
    CHECK(crc8(frame) == frame[3]);
    CHECK(memcmp(frame + 4, frame + 8, 4) == 0);
    encoder.encode(pcm, next);
    CHECK(crc8(next) == next[3] && memcmp(frame, next, 112) != 0);
    memset(next, 0x5A, sizeof(next));
    encoder.reset();
    encoder.encode(pcm, next);
    CHECK(memcmp(frame, next, 112) == 0);
    printf("Tone samples total=%u\n", total);
}
