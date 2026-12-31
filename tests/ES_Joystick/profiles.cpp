#include "ProfileTests.h"
#include "core/PlayerColor.h"
#include "controllers/PS4/LightBar.h"
#include <stdio.h>

// Interleave HID reports from two input queues.
// This test uses the in-memory parsers without a simulated radio.
static int testPair(unsigned& total) {
    using namespace ProfileTests;
    total = 0;
#define CHECK_PAIR(x)                                                                                \
    do {                                                                                             \
        ++total;                                                                                     \
        if (!(x)) return __LINE__;                                                                   \
    } while (0)
#if ES_JOY_MINI && ES_JOY_PS4
    const uint8_t miniLeftX[] = {4, 0, 127, 127, 128, 0x16, 0, 0, 0};
    const uint8_t miniUpTriangle[] = {3, 0xB5, 0, 0x24, 2};
    const uint8_t psRightCircle[] = {1, 255, 128, 0, 255, 0x42, 0, 0, 51, 222};
    const uint8_t psReleased[] = {1, 128, 128, 128, 128, 8, 0, 0, 0, 0};
    for (unsigned pos = 0; pos < 2; ++pos) {
        Profiles players[2];
        Profiles& m = players[pos];
        Profiles& p = players[1 - pos];
        const InputState& mini = m.current;
        const InputState& play = p.current;
        CHECK_PAIR(isNeutral(mini) && isNeutral(play));
        for (unsigned i = 0; i < 2; ++i) {
            if (i == pos) {
                CHECK_PAIR(m.receive(Model::AUTO, miniLeftX, sizeof(miniLeftX), 0));
                CHECK_PAIR(matchesMini(mini, Mode::GAME, left, X) && mini.x == -512);
            } else {
                CHECK_PAIR(p.receive(Model::PS4, psRightCircle, sizeof(psRightCircle), 0));
                CHECK_PAIR(play.model == Model::PS4 && play.directions == right && play.buttons == A);
            }
            if (!i) CHECK_PAIR(isNeutral(players[1].current));
        }
        CHECK_PAIR(mini.buttons == X && play.buttons == A && mini.directions == left &&
                   play.directions == right);
        CHECK_PAIR(play.x == 511 && play.y == 0 && play.rx == -512 && play.ry == 511 &&
                   play.l2 == 51 && play.r2 == 222);
        const InputState initialMini = mini, initialPS = play;
        CHECK_PAIR(rejects(m, Model::PS4, psRightCircle, sizeof(psRightCircle)));
        CHECK_PAIR(rejects(p, Model::MINI, miniLeftX, sizeof(miniLeftX)));
        CHECK_PAIR(!mini.differs(initialMini) && !play.differs(initialPS));

        // Releases are independent, even when both players hold X.
        CHECK_PAIR(p.receive(Model::PS4, ps4X, sizeof(ps4X), 5));
        CHECK_PAIR(play.buttons == X && !mini.differs(initialMini));
        CHECK_PAIR(m.receive(Model::MINI, center, sizeof(center), 7));
        CHECK_PAIR(matchesMini(mini, Mode::GAME, 0, 0) && play.buttons == X);
        CHECK_PAIR(m.receive(Model::MINI, gameX, sizeof(gameX), 5));
        CHECK_PAIR(p.receive(Model::PS4, psReleased, sizeof(psReleased), 4));
        CHECK_PAIR(mini.buttons == X && !play.buttons && !play.directions);

        // PS4 packets cannot change the Mini switch confirmation.
        CHECK_PAIR(m.receive(Model::MINI, switchPrefix, sizeof(switchPrefix), 500));
        CHECK_PAIR(p.receive(Model::PS4, psRightCircle, sizeof(psRightCircle), 4));
        CHECK_PAIR(m.receive(Model::MINI, switchSignal, sizeof(switchSignal), 5));
        CHECK_PAIR(mini.mode == Mode::KEY && !mini.confirmed && !mini.buttons && !mini.directions);
        CHECK_PAIR(!play.differs(initialPS));
        CHECK_PAIR(m.receive(Model::MINI, enter, sizeof(enter), 7));
        CHECK_PAIR(m.receive(Model::MINI, miniUpTriangle, sizeof(miniUpTriangle), 1));
        CHECK_PAIR(matchesMini(mini, Mode::KEY, up, TRI | A) && mini.y == -512);
        const InputState miniKey = mini;
        // The Mini must retain its command during continuous PS4 input.
        for (unsigned k = 0; k < 256; ++k) {
            const uint8_t report[] = {
                1, 128, 128, 128, 128, uint8_t(0x20 | (k & 7)), 0, 0, uint8_t(k), uint8_t(255 - k)};
            CHECK_PAIR(p.receive(Model::PS4, report, sizeof(report), 5));
            CHECK_PAIR(play.buttons == X && play.directions == hat[k & 7] && play.l2 == k &&
                       play.r2 == 255 - k);
            CHECK_PAIR(!mini.differs(miniKey));
        }
        // PS4 disconnects and returns while a KEY command stays pressed.
        p.reset();
        CHECK_PAIR(isNeutral(play) && !mini.differs(miniKey));
        CHECK_PAIR(p.receive(Model::PS4, psRightCircle, sizeof(psRightCircle), 0));
        CHECK_PAIR(!play.differs(initialPS) && !mini.differs(miniKey));
        CHECK_PAIR(m.receive(Model::MINI, releaseMedia, sizeof(releaseMedia), 1300));
        CHECK_PAIR(matchesMini(mini, Mode::KEY, 0, A) && !play.differs(initialPS));
        CHECK_PAIR(m.receive(Model::MINI, releaseA, sizeof(releaseA), 5));
        CHECK_PAIR(matchesMini(mini, Mode::KEY, 0, 0) && !play.differs(initialPS));
        CHECK_PAIR(m.receive(Model::MINI, switchPrefix, sizeof(switchPrefix), 1400));
        CHECK_PAIR(p.receive(Model::PS4, psRightCircle, sizeof(psRightCircle), 4));
        CHECK_PAIR(m.receive(Model::MINI, switchSignal, sizeof(switchSignal), 5));
        CHECK_PAIR(mini.mode == Mode::GAME && !mini.confirmed && !play.differs(initialPS));
        CHECK_PAIR(m.receive(Model::MINI, miniLeftX, sizeof(miniLeftX), 8));
        CHECK_PAIR(!mini.differs(initialMini));
        // Mini disconnects and returns with a PS4 button still held.
        m.reset();
        CHECK_PAIR(isNeutral(mini) && !play.differs(initialPS));
        CHECK_PAIR(m.receive(Model::MINI, center, sizeof(center), 0));
        CHECK_PAIR(mini.model == Model::MINI && !mini.confirmed && mini.mode == Mode::UNKNOWN);
        CHECK_PAIR(!mini.buttons && !mini.directions && !play.differs(initialPS));
        CHECK_PAIR(m.receive(Model::MINI, gameX, sizeof(gameX), 10));
        CHECK_PAIR(matchesMini(mini, Mode::GAME, 0, X) && !play.differs(initialPS));
        m.reset();
        p.reset();
        CHECK_PAIR(isNeutral(mini) && isNeutral(play));
    }
#endif
#undef CHECK_PAIR
    return 0;
}

// Independent zlib.crc32 values for the first 75 bytes of reports
// in formats 0 and 1, with both motors off.
static int testColors(unsigned& total) {
    using esjoy::PlayerColor;
#define CHECK_COLOR(x)                                                                               \
    do {                                                                                             \
        ++total;                                                                                     \
        if (!(x)) return __LINE__;                                                                   \
    } while (0)
    total = 0;
    const auto j1 = PlayerColor::defaultFor(1), j2 = PlayerColor::defaultFor(2);
    const auto j3 = PlayerColor::defaultFor(3), j4 = PlayerColor::defaultFor(4);
    CHECK_COLOR(j1.rgb565() == 0xFFC2 && j1.r == 255 && j1.g == 251 && j1.b == 16);
    CHECK_COLOR(j2.rgb565() == 0x465F && j2.r == 66 && j2.g == 203 && j2.b == 255);
    CHECK_COLOR(j1.bgr565() == 0x17DF && j2.bgr565() == 0xFE48);
    CHECK_COLOR(j3.rgb565() == 0x17E6 && j3.r == 16 && j3.g == 255 && j3.b == 49);
    CHECK_COLOR(j4.rgb565() == 0xC23F && j4.r == 198 && j4.g == 69 && j4.b == 255);
    CHECK_COLOR(j3.bgr565() == 0x37E2 && j4.bgr565() == 0xFA38);
    CHECK_COLOR(PlayerColor::defaultFor(0).rgb565() == 0);
    CHECK_COLOR(PlayerColor::defaultFor(5).rgb565() == 0);
    CHECK_COLOR(PlayerColor::defaultFor(255).rgb565() == 0);
    CHECK_COLOR(esjoy::ps4::buildLightBarReport(j1, nullptr, 79) == 0);
    uint8_t block[84], original[84];
    memset(original, 0xAD, sizeof(original));
    memcpy(block, original, sizeof(block));
    for (size_t size = 0; size < 79; ++size) {
        CHECK_COLOR(esjoy::ps4::buildLightBarReport(j2, block + 2, size) == 0);
        CHECK_COLOR(memcmp(block, original, sizeof(block)) == 0);
    }
    const struct Case {
        PlayerColor color;
        uint32_t crc, crc1;
    } cases[] = {{j1, 0x58477F97u, 0x3C378D7Bu},
                 {j2, 0x878256F5u, 0xE3F2A419u},
                 {j3, 0x5C5B6C03u, 0x382B9EEFu},
                 {j4, 0xF9E9B831u, 0x9D994ADDu},
                 {{0, 0, 0}, 0x5C89B768u, 0x38F94584u},
                 {{16, 251, 255}, 0x38C7DA53u, 0x5CB728BFu},
                 {{255, 203, 66}, 0xB3B70921u, 0xD7C7FBCDu},
                 {{255, 255, 255}, 0x54400A29u, 0x3030F8C5u},
                 {{255, 0, 0}, 0x1B88E23Fu, 0x7FF810D3u},
                 {{0, 255, 0}, 0xEF139F86u, 0x8B636D6Au},
                 {{0, 0, 255}, 0xA0DB7790u, 0xC4AB857Cu},
                 {{254, 1, 114}, 0x7A7D807Cu, 0x1E0D7290u},
                 {{13, 90, 222}, 0x6FF8E184u, 0x0B881368u}};
    const uint8_t header[4][5] = {{0xA2, 0x11, 0xC8, 0, 3},
                                  {0xA2, 0x11, 0xC4, 0, 7},
                                  {0x52, 0x11, 0x80, 0, 0xFF},
                                  {0xA2, 0x05, 7, 0, 0}};
    // Unknown formats and undersized buffers must leave every original
    // byte intact, including buffers shared by multiple players.
    for (unsigned f = 0; f <= 255; ++f) {
        const size_t n = f == 3 ? 33 : 79;
        CHECK_COLOR(esjoy::ps4::buildLightBarReport(j1, nullptr, n, uint8_t(f)) == 0);
        if (f == 0) continue; // Short buffers for the default format were covered above.
        const size_t start = f < 4 ? 0 : n, end = f < 4 ? n : n + 1;
        for (size_t size = start; size < end; ++size) {
            CHECK_COLOR(esjoy::ps4::buildLightBarReport(j1, block + 2, size, uint8_t(f)) == 0);
            CHECK_COLOR(memcmp(block, original, sizeof(block)) == 0);
        }
    }
    for (const auto& item : cases) {
        const auto c = item.color;
        CHECK_COLOR(c.rgb565() == (c.r / 8 * 2048 + c.g / 4 * 32 + c.b / 8));
        CHECK_COLOR(c.bgr565() == (c.b / 8 * 2048 + c.g / 4 * 32 + c.r / 8));
        for (size_t size = 79; size <= 81; ++size) {
            memcpy(block, original, sizeof(block));
            uint8_t* p = block + 2;
            CHECK_COLOR(esjoy::ps4::buildLightBarReport(c, p, size) == 79);
            CHECK_COLOR(block[0] == 0xAD && block[1] == 0xAD);
            CHECK_COLOR(p[79] == 0xAD && p[80] == 0xAD && p[81] == 0xAD);
            CHECK_COLOR(p[0] == 0xA2 && p[1] == 0x11 && p[2] == 0xC8);
            CHECK_COLOR(p[3] == 0 && p[4] == 0x03 && p[5] == 0 && p[6] == 0);
            CHECK_COLOR(p[7] == 0 && p[8] == 0);
            CHECK_COLOR(p[9] == c.r && p[10] == c.g && p[11] == c.b);
            uint8_t reserved = 0;
            for (int k = 12; k < 75; ++k)
                reserved |= p[k];
            CHECK_COLOR(reserved == 0);
            const uint32_t crc =
                p[75] | uint32_t(p[76]) << 8 | uint32_t(p[77]) << 16 | uint32_t(p[78]) << 24;
            CHECK_COLOR(crc == item.crc);
        }
        for (uint8_t f = 0; f < 4; ++f) {
            const size_t n = f == 3 ? 33 : 79;
            const size_t pos = f == 3 ? 7 : 9;
            uint8_t expected[79] = {};
            memcpy(expected, header[f], 5);
            expected[pos] = c.r;
            expected[pos + 1] = c.g;
            expected[pos + 2] = c.b;
            if (f < 2) {
                const uint32_t crc = f ? item.crc1 : item.crc;
                for (int k = 0; k < 4; ++k)
                    expected[75 + k] = uint8_t(crc >> (8 * k));
            }
            for (size_t size = n; size <= n + 2; ++size) {
                memcpy(block, original, sizeof(block));
                CHECK_COLOR(esjoy::ps4::buildLightBarReport(c, block + 2, size, f) == n);
                CHECK_COLOR(memcmp(block + 2, expected, n) == 0);
                CHECK_COLOR(memcmp(block, original, 2) == 0);
                CHECK_COLOR(memcmp(block + 2 + n, original + 2 + n, sizeof(block) - 2 - n) == 0);
            }
        }
    }
    // Reusing a buffer for another player must replace the entire
    // packet without changing the player colors.
    uint8_t a[79], b[79];
    CHECK_COLOR(esjoy::ps4::buildLightBarReport(j1, a, sizeof(a)) == 79 &&
                esjoy::ps4::buildLightBarReport(j2, b, sizeof(b)) == 79);
    CHECK_COLOR(memcmp(a, b, sizeof(a)) != 0);
    CHECK_COLOR(esjoy::ps4::buildLightBarReport(j2, a, sizeof(a)) == 79 &&
                memcmp(a, b, sizeof(a)) == 0);
    CHECK_COLOR(esjoy::ps4::buildLightBarReport(j1, a, sizeof(a)) == 79 && a[9] == 255 && b[9] == 66);
#undef CHECK_COLOR
    return 0;
}

int main() {
    unsigned profiles = 0, pairs = 0, colors = 0;
    const int profileFailure = testProfiles(profiles);
    const int pairFailure = testPair(pairs);
    const int colorFailure = testColors(colors);
    printf("MINI=%d PS4=%d CP11=%u CP12=%u RGB=%u total=%u\n", ES_JOY_MINI, ES_JOY_PS4, profiles,
           pairs, colors, profiles + pairs + colors);
    if (profileFailure) printf("Failure in ProfileTests.h at line %d\n", profileFailure);
    if (pairFailure) printf("Failure in profiles.cpp at line %d\n", pairFailure);
    if (colorFailure) printf("RGB failure in profiles.cpp at line %d\n", colorFailure);
    return profileFailure || pairFailure || colorFailure;
}
