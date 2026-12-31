#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "controllers/PS4/Microphone.h"

using Meter = esjoy::ps4::MicrophoneMeter;
static unsigned checks;

static void expect(const uint8_t* report, size_t length, unsigned count, uint8_t expected) {
    uint8_t level = 255;
    assert(Meter::measure(report, length, level) == count);
    assert(level == expected);
    ++checks;
}

int main() {
    expect(nullptr, 142, 0, 0);
    assert(!Meter::validPacket(nullptr, 399));
    uint8_t hid[548] = {0xA1};
    auto* r = hid + 1;
    // State + mSBC. A silent but valid frame still counts.
    r[0] = 0x12;
    r[1] = r[2] = 0x80;
    r[80] = 1;
    r[81] = 0xAD;
    r[84] = 0xC5;
    expect(r, 142, 1, 0);
    r[84] = 0xD5;
    r[85] = 0x90;
    expect(r, 142, 1, 60);
    r[84] = 0x7E;
    r[85] = 0;
    r[88] = 0x0F;
    expect(r, 142, 1, 100);
    for (size_t n = 0; n < 142; ++n) expect(r, n, 0, 0);
    expect(r, 548, 0, 0);
    r[84] ^= 1;
    expect(r, 142, 0, 0);

    // Mono SBC, 8 bands, 16 blocks, bitpool 24. Compact report without state.
    memset(r, 0, 547);
    r[0] = 0x12;
    r[2] = 128;
    r[5] = 3;
    const uint8_t mono[] = {0x9C, 0x31, 24, 0x49, 0x30};
    memcpy(r + 6, mono, sizeof(mono));
    expect(r, 142, 1, 20);
    r[5] = 0x24;
    expect(r, 142, 0, 0);
    r[5] = 3;
    r[2] = 0;
    expect(r, 142, 0, 0);
    r[2] = 128;
    r[0] = 0x11;
    r[1] = 128;
    expect(r, 78, 0, 0);
    r[1] = 0;
    expect(r, 78, 1, 20);
    r[0] = 0x10;
    expect(r, 78, 0, 0);
    r[0] = 0x1A;
    expect(r, 78, 0, 0);

    // Pair of 58-byte frames. Damage to one header must not affect its neighbor.
    memset(r, 0, 547);
    r[0] = 0x13;
    r[1] = r[2] = 128;
    r[80] = 2;
    const uint8_t first[] = {0x9C, 0x31, 25, 0x23, 0x30};
    const uint8_t second[] = {0x9C, 0x31, 25, 0x5C, 0x90};
    memcpy(r + 81, first, sizeof(first));
    memcpy(r + 139, second, sizeof(second));
    expect(r, 206, 2, 60);
    expect(r, 205, 0, 0);
    r[142] ^= 1;
    expect(r, 206, 1, 20);
    r[84] ^= 1;
    expect(r, 206, 0, 0);
    r[142] ^= 1;
    expect(r, 206, 1, 60);
    r[0] = 0x12;
    expect(r, 206, 0, 0);

    // Larger groups, including the 398-byte headset report seen in CP08.
    struct Group { uint8_t id, frames; size_t size; };
    const Group groups[] = {{0x14, 4, 270}, {0x15, 6, 334}, {0x16, 8, 398},
                            {0x17, 10, 462}, {0x18, 12, 526}};
    for (const auto& group : groups) {
        memset(r, 0, 547);
        r[0] = group.id;
        r[1] = r[2] = 128;
        r[80] = group.frames;
        for (unsigned k = 0; k < group.frames; ++k) {
            uint8_t* q = r + 81 + 36 * k;
            q[0] = 0x9C;
            q[1] = 0x31;
            q[2] = 0x0E;
            q[3] = k + 1 == group.frames ? 0x08 : 0xC6;
            q[4] = k + 1 == group.frames ? 0xC0 : 0x30;
        }
        expect(r, group.size, group.frames, 80);
        expect(r, group.size - 1, 0, 0);
        expect(r, group.size + 1, 0, 0);
        ++r[80];
        expect(r, group.size, 0, 0);
        --r[80];
        --r[0];
        expect(r, group.size - 64, 0, 0);
        ++r[0];
        if (group.frames == 8) {
            // Precomputed independently using zlib.crc32(hid[0:395]).
            const uint8_t crc[] = {0x70, 0x58, 0x96, 0x05};
            memcpy(hid + 395, crc, 4);
            assert(Meter::validPacket(hid, 399));
            expect(r, 398, 8, 80);
            for (size_t i = 0; i < 399; ++i) {
                hid[i] ^= 1;
                assert(!Meter::validPacket(hid, 399));
                hid[i] ^= 1;
            }
            assert(!Meter::validPacket(hid, 398));
            assert(!Meter::validPacket(hid, 549));
        }
        r[84 + 36 * (group.frames - 1)] ^= 1;
        expect(r, group.size, group.frames - 1, 20);
        for (unsigned k = 0; k + 1 < group.frames; ++k) r[84 + 36 * k] ^= 1;
        expect(r, group.size, 0, 0);
    }
    printf("Microphone: %u frame checks and 399 damaged packets total=%u\n", checks, checks + 399);
    return 0;
}
