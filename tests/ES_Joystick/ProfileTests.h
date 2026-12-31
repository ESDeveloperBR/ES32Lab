#pragma once
#include <Arduino.h>
#include <ES32Lab.h>
#include "core/Profiles.h"

namespace ProfileTests {
using namespace esjoy;
constexpr uint8_t up = 1, down = 2, left = 4, right = 8;
constexpr uint16_t X = 1, A = 2, IOS = 4, TRI = 8, START = 16;
const uint8_t hat[8] = {1, 9, 8, 10, 2, 6, 4, 5};
const uint8_t center[] = {4, 127, 127, 127, 128, 0x0F, 0, 0, 0};
const uint8_t gameX[] = {4, 127, 127, 127, 128, 0x1F, 0, 0, 0};
const uint8_t switchPrefix[] = {4, 127, 128, 127, 128, 0x0F, 0, 0, 0};
const uint8_t switchSignal[] = {3, 0xB8, 0, 0, 0};
const uint8_t enter[] = {1, 0x28, 0, 0, 0, 0, 0, 0, 0};
const uint8_t releaseA[] = {1, 0, 0, 0, 0, 0, 0, 0, 0};
const uint8_t releaseMedia[] = {3, 0, 0, 0, 0};
const uint8_t keyX[] = {3, 0xEA, 0, 0, 0};
const uint8_t ps4X[] = {1, 128, 128, 128, 128, 0x28, 0, 0, 0, 0};
inline bool isNeutral(const InputState& a) {
    return a.model == Model::AUTO && a.mode == Mode::UNKNOWN && !a.confirmed && !a.directions &&
           !a.buttons && !a.x && !a.y && !a.rx && !a.ry && !a.l2 && !a.r2;
}
inline bool rejects(Profiles& f, Model hint, const uint8_t* p, size_t n) {
    const InputState before = f.current;
    return !f.receive(hint, p, n, 7) && !before.differs(f.current);
}
inline bool matchesMini(const InputState& e, Mode mode, unsigned dir, unsigned btn) {
    return e.model == Model::MINI && e.mode == mode && e.confirmed && e.directions == dir &&
           e.buttons == btn && !e.rx && !e.ry && !e.l2 && !e.r2;
}
inline int normalized(unsigned raw) {
    if (raw < 120) return -int((120 - raw) * (512.0 / 120.0) + 0.5);
    if (raw > 135) return int((raw - 135) * (511.0 / 120.0) + 0.5);
    return 0;
}
inline unsigned expectedDirection(unsigned x, unsigned y) {
    return (x < 72 ? 4u : x > 184 ? 8u : 0u) | (y < 72 ? 1u : y > 184 ? 2u : 0u);
}
} // namespace ProfileTests

inline int testProfiles(unsigned& total) {
    using namespace ProfileTests;
    using namespace esjoy;
    total = 0;
#define CHECK_PROFILE(x)                                                                             \
    do {                                                                                             \
        ++total;                                                                                     \
        if (!(x)) return __LINE__;                                                                   \
    } while (0)
    Profiles f;
    const InputState zero{};
    const InputState& a = f.current;
    CHECK_PROFILE(isNeutral(a) && isNeutral(zero) && !a.differs(zero));
#define CHECK_DIFFERENCE(field, value)                                                               \
    do {                                                                                             \
        InputState e = zero;                                                                         \
        e.field = value;                                                                             \
        CHECK_PROFILE(zero.differs(e) && e.differs(zero) && !e.differs(e));                          \
    } while (0)
    CHECK_DIFFERENCE(model, Model::PS4);
    CHECK_DIFFERENCE(mode, Mode::KEY);
    CHECK_DIFFERENCE(confirmed, true);
    CHECK_DIFFERENCE(directions, 1);
    CHECK_DIFFERENCE(buttons, 8192);
    CHECK_DIFFERENCE(x, -512);
    CHECK_DIFFERENCE(y, 511);
    CHECK_DIFFERENCE(rx, -1);
    CHECK_DIFFERENCE(ry, 1);
    CHECK_DIFFERENCE(l2, 255);
    CHECK_DIFFERENCE(r2, 145);
#undef CHECK_DIFFERENCE
    const Model hints[] = {Model::AUTO, Model::MINI, Model::PS4};
    for (const auto hint : hints) {
        uint8_t invalid[80] = {0xFF};
        CHECK_PROFILE(rejects(f, hint, nullptr, 78));
        CHECK_PROFILE(rejects(f, hint, gameX, 0));
        for (unsigned n = 1; n <= 80; ++n)
            CHECK_PROFILE(rejects(f, hint, invalid, n));
    }
    CHECK_PROFILE(rejects(f, Model::AUTO, enter, sizeof(enter)));
    CHECK_PROFILE(rejects(f, Model::AUTO, keyX, sizeof(keyX)));
    CHECK_PROFILE(isNeutral(a));
    CHECK_PROFILE(rejects(f, Model::AUTO, ps4X, sizeof(ps4X)));
    CHECK_PROFILE(rejects(f, Model::MINI, ps4X, sizeof(ps4X)));
    CHECK_PROFILE(rejects(f, Model::PS4, gameX, sizeof(gameX)));
    uint8_t fullReport[78] = {0x11, 0x80};
    memcpy(fullReport + 3, ps4X + 1, 9);
    CHECK_PROFILE(rejects(f, Model::MINI, fullReport, 78));
    // Without a model hint, a Mini must match the B43 signature.
#if ES_JOY_MINI
    {
        const uint8_t badFields[][2] = {{3, 126}, {4, 129}, {5, 0x1A}, {6, 1},
                                        {6, 128}, {7, 255}, {8, 1}};
        for (const auto& item : badFields) {
            uint8_t p[9];
            memcpy(p, gameX, 9);
            p[item[0]] = item[1];
            CHECK_PROFILE(rejects(f, Model::AUTO, p, 9) && isNeutral(a));
        }
        CHECK_PROFILE(f.receive(Model::AUTO, center, 9, 1));
        CHECK_PROFILE(a.model == Model::MINI && a.mode == Mode::UNKNOWN && !a.confirmed);
        struct Example {
            uint8_t x, y, h, b;
            unsigned dir, btn;
        };
        // Measured MOCUTE-032 B43 reports with buttons mapped by position.
        const Example cases[] = {{191, 4, 0, 0, up, 0},       {246, 4, 1, 0, up | right, 0},
                                 {245, 190, 2, 0, right, 0},  {245, 255, 3, 0, down | right, 0},
                                 {190, 255, 4, 0, down, 0},   {19, 242, 5, 0, down | left, 0},
                                 {0, 190, 6, 0, left, 0},     {32, 7, 7, 0, up | left, 0},
                                 {127, 127, 0x1F, 0, 0, X},   {127, 127, 0x8F, 0, 0, TRI},
                                 {127, 127, 0x4F, 0, 0, IOS}, {127, 127, 0x2F, 0, 0, A},
                                 {127, 127, 0xFF, 0, 0, 15},  {246, 7, 0x21, 0, up | right, A},
                                 {0, 127, 0x26, 0, left, A},  {127, 127, 0x0F, 8, 0, START},
                                 {127, 127, 0x0F, 0, 0, 0}};
        for (const auto& c : cases) {
            const uint8_t p[] = {4, c.x, c.y, 127, 128, c.h, c.b, 0, 0};
            CHECK_PROFILE(f.receive(Model::AUTO, p, 9, 15) &&
                          matchesMini(a, Mode::GAME, c.dir, c.btn));
            CHECK_PROFILE(a.x == normalized(c.x) && a.y == normalized(c.y));
            const InputState before = a;
            CHECK_PROFILE(f.receive(Model::AUTO, p, 9, 15) && !a.differs(before));
        }
        for (unsigned k = 0; k < 256; ++k) {
            uint8_t p[] = {
                4, uint8_t(k), uint8_t(255 - k), 127, 128, uint8_t(15 | (k << 4)), uint8_t(k), 0, 0};
            CHECK_PROFILE(f.receive(Model::MINI, p, 9, 1));
            CHECK_PROFILE(a.x == normalized(k) && a.y == normalized(255 - k));
            CHECK_PROFILE(matchesMini(a, Mode::GAME, expectedDirection(k, 255 - k),
                                      (k & 15) | ((k & 8) ? 16 : 0)));
        }
        // In KEY mode, combine two media controls and release Enter independently.
        struct Key {
            uint16_t code;
            unsigned d, b;
        };
        const Key keys[] = {{0xB5, up, 0}, {0xB6, down, 0}, {0xB3, left, 0}, {0xB4, right, 0},
                            {0xEA, 0, X},  {0xE9, 0, IOS},  {0x224, 0, TRI}, {0xCD, 0, START}};
        for (const auto& t : keys)
            for (const auto& u : keys) {
                const uint8_t p[] = {3, uint8_t(t.code), uint8_t(t.code >> 8), uint8_t(u.code),
                                     uint8_t(u.code >> 8)};
                const unsigned dir = t.d | u.d, btn = t.b | u.b;
                CHECK_PROFILE(f.receive(Model::AUTO, p, 5, 1) && matchesMini(a, Mode::KEY, dir, btn));
                const int ex = (dir & 12) == 4 ? -512 : (dir & 12) == 8 ? 511 : 0;
                const int ey = (dir & 3) == 1 ? -512 : (dir & 3) == 2 ? 511 : 0;
                CHECK_PROFILE(a.x == ex && a.y == ey);
                CHECK_PROFILE(f.receive(Model::AUTO, enter, 9, 1) &&
                              matchesMini(a, Mode::KEY, dir, btn | A));
                CHECK_PROFILE(f.receive(Model::AUTO, releaseMedia, 5, 1) &&
                              matchesMini(a, Mode::KEY, 0, A));
                CHECK_PROFILE(f.receive(Model::AUTO, releaseA, 9, 1) &&
                              matchesMini(a, Mode::KEY, 0, 0));
            }
        for (unsigned slot = 1; slot < 9; ++slot) {
            uint8_t k[9] = {1};
            k[slot] = 0x28;
            CHECK_PROFILE(f.receive(Model::MINI, k, 9, 1) && matchesMini(a, Mode::KEY, 0, A));
            CHECK_PROFILE(f.receive(Model::MINI, keyX, 5, 1) && matchesMini(a, Mode::KEY, 0, X | A));
            CHECK_PROFILE(f.receive(Model::MINI, releaseA, 9, 1) && matchesMini(a, Mode::KEY, 0, X));
            CHECK_PROFILE(f.receive(Model::MINI, releaseMedia, 5, 1) &&
                          matchesMini(a, Mode::KEY, 0, 0));
        }
        // An established Mini session cannot switch profiles by accident.
        CHECK_PROFILE(rejects(f, Model::PS4, ps4X, sizeof(ps4X)));
        CHECK_PROFILE(rejects(f, Model::AUTO, fullReport, sizeof(fullReport)));
        CHECK_PROFILE(rejects(f, Model::AUTO, ps4X, sizeof(ps4X)));
        CHECK_PROFILE(rejects(f, Model::PS4, gameX, 9));
        // Mode switch pulses, including the long repeat interval observed in CP02.
        f.reset();
        auto toggle = [&](uint32_t waitTime, uint32_t dt) -> bool {
            return f.receive(Model::MINI, switchPrefix, 9, waitTime) &&
                   f.receive(Model::AUTO, switchSignal, 5, dt);
        };
        CHECK_PROFILE(toggle(500, 5) && a.mode == Mode::UNKNOWN && !a.confirmed);
        CHECK_PROFILE(f.receive(Model::AUTO, center, 9, 4) && a.mode == Mode::UNKNOWN);
        CHECK_PROFILE(f.receive(Model::AUTO, gameX, 9, 300) && matchesMini(a, Mode::GAME, 0, X));
        CHECK_PROFILE(toggle(500, 5) && a.mode == Mode::KEY && !a.confirmed && !a.buttons &&
                      !a.directions);
        for (unsigned i = 1; i < 9; ++i)
            CHECK_PROFILE(toggle(110, 5) && a.mode == Mode::KEY && !a.confirmed);
        CHECK_PROFILE(f.receive(Model::AUTO, center, 9, 2) && a.mode == Mode::KEY && !a.confirmed);
        CHECK_PROFILE(toggle(3000, 5) && a.mode == Mode::GAME && !a.confirmed);
        for (unsigned i = 1; i < 17; ++i)
            CHECK_PROFILE(toggle(i == 4 ? 1060 : 120, 5) && a.mode == Mode::GAME && !a.confirmed);
        CHECK_PROFILE(f.receive(Model::AUTO, keyX, 5, 15) && matchesMini(a, Mode::KEY, 0, X));
        CHECK_PROFILE(f.receive(Model::AUTO, releaseMedia, 5, 1) && matchesMini(a, Mode::KEY, 0, 0));
        CHECK_PROFILE(f.receive(Model::AUTO, switchSignal, 5, 600) &&
                      matchesMini(a, Mode::KEY, 0, 0));
        CHECK_PROFILE(toggle(300, 101) && matchesMini(a, Mode::KEY, 0, 0));
        CHECK_PROFILE(toggle(300, 100) && a.mode == Mode::GAME && !a.confirmed);
        CHECK_PROFILE(f.receive(Model::AUTO, gameX, 9, 20) && matchesMini(a, Mode::GAME, 0, X));
        f.reset();
        CHECK_PROFILE(f.receive(Model::MINI, enter, 9, 7) && matchesMini(a, Mode::KEY, 0, A));
        f.reset();
        CHECK_PROFILE(f.receive(Model::MINI, keyX, 5, 7) && matchesMini(a, Mode::KEY, 0, X));
        f.reset();
    }
#else
    CHECK_PROFILE(rejects(f, Model::AUTO, gameX, 9));
    CHECK_PROFILE(rejects(f, Model::MINI, gameX, 9));
    CHECK_PROFILE(rejects(f, Model::MINI, keyX, 5));
    CHECK_PROFILE(rejects(f, Model::MINI, enter, 9));
#endif
    // PS4
#if ES_JOY_PS4
    {
        fullReport[1] = 0;
        CHECK_PROFILE(rejects(f, Model::AUTO, fullReport, 78));
        CHECK_PROFILE(rejects(f, Model::PS4, fullReport, 78));
        fullReport[1] = 128;
        CHECK_PROFILE(f.receive(Model::AUTO, fullReport, 78, 1) && a.model == Model::PS4);
        CHECK_PROFILE(a.confirmed && a.mode == Mode::UNKNOWN && !a.directions && a.buttons == X);
        const InputState saved = a;
        CHECK_PROFILE(f.receive(Model::AUTO, ps4X, 10, 1) && !a.differs(saved));
        CHECK_PROFILE(rejects(f, Model::MINI, gameX, 9));
        CHECK_PROFILE(rejects(f, Model::AUTO, gameX, 9));
        CHECK_PROFILE(rejects(f, Model::MINI, ps4X, 10));
        CHECK_PROFILE(rejects(f, Model::AUTO, enter, 9));
        CHECK_PROFILE(rejects(f, Model::AUTO, keyX, 5));
        for (unsigned extended = 0; extended < 2; ++extended) {
            f.reset();
            uint8_t p[80] = {};
            const unsigned n = extended ? 78 : 10;
            p[0] = extended ? 0x11 : 1;
            uint8_t* b = p + (extended ? 3 : 1);
            if (extended) p[1] = 0x80;
            b[0] = b[1] = b[2] = b[3] = 128;
            b[4] = 8;
            CHECK_PROFILE(f.receive(Model::PS4, p, n, 1) && a.model == Model::PS4);
            CHECK_PROFILE(a.confirmed && !a.directions && !a.buttons && !a.x && !a.y && !a.rx &&
                          !a.ry);
            for (unsigned size = 0; size <= 80; ++size)
                if (size != n) CHECK_PROFILE(rejects(f, Model::PS4, p, size));
            for (unsigned h = 0; h < 16; ++h) {
                b[4] = uint8_t(h);
                if (h > 8 && h != 15) {
                    CHECK_PROFILE(rejects(f, Model::AUTO, p, n));
                    continue;
                }
                CHECK_PROFILE(f.receive(Model::AUTO, p, n, 1) &&
                              a.directions == (h < 8 ? hat[h] : 0));
            }
            // Map native DS4 indices to the shared button positions.
            const uint16_t pos[14] = {IOS, X,   A,     TRI,  32,   64,   128,
                                      256, 512, START, 1024, 2048, 4096, 8192};
            for (unsigned k = 0; k < 14; ++k) {
                const uint16_t bit = uint16_t(1u << k);
                b[4] = uint8_t(8 | (bit << 4));
                b[5] = uint8_t(bit >> 4);
                b[6] = uint8_t(0xFC | (bit >> 12));
                CHECK_PROFILE(f.receive(Model::AUTO, p, n, 1) && !a.directions &&
                              a.buttons == pos[k]);
            }
            b[4] = 0xF1;
            b[5] = b[6] = 255;
            CHECK_PROFILE(f.receive(Model::AUTO, p, n, 1) && a.directions == 9 &&
                          a.buttons == 0x3FFF);
            b[4] = 0x21;
            b[5] = b[6] = 0;
            b[0] = 0;
            b[1] = 255;
            CHECK_PROFILE(f.receive(Model::AUTO, p, n, 1) && a.directions == 9 && a.buttons == X);
            CHECK_PROFILE(a.x == -512 && a.y == 511);
            b[4] = 8;
            b[6] = 0xFC;
            for (unsigned k = 0; k < 256; ++k) {
                b[0] = uint8_t(k);
                b[1] = uint8_t(255 - k);
                b[2] = uint8_t(255 - k);
                b[3] = uint8_t(k);
                b[7] = uint8_t(k);
                b[8] = uint8_t(255 - k);
                CHECK_PROFILE(f.receive(Model::AUTO, p, n, 1) && !a.buttons);
                CHECK_PROFILE(a.directions == expectedDirection(k, 255 - k) && a.l2 == k &&
                              a.r2 == 255 - k);
                CHECK_PROFILE(a.x == normalized(k) && a.y == normalized(255 - k) && a.rx == a.y &&
                              a.ry == a.x);
            }
            b[0] = b[1] = 128;
            b[2] = 0;
            b[3] = 255;
            CHECK_PROFILE(f.receive(Model::AUTO, p, n, 1) && !a.directions && a.rx == -512 &&
                          a.ry == 511);
        }
        f.reset();
    }
#else
    CHECK_PROFILE(rejects(f, Model::AUTO, fullReport, 78));
    CHECK_PROFILE(rejects(f, Model::PS4, fullReport, 78));
    CHECK_PROFILE(rejects(f, Model::PS4, ps4X, 10));
#endif
    // Switch profiles between sessions.
#if ES_JOY_MINI && ES_JOY_PS4
    for (unsigned roundIndex = 0; roundIndex < 4; ++roundIndex) {
        f.reset();
        CHECK_PROFILE(isNeutral(a));
        CHECK_PROFILE(f.receive(Model::AUTO, gameX, 9, 0) && matchesMini(a, Mode::GAME, 0, X));
        CHECK_PROFILE(f.receive(Model::AUTO, switchPrefix, 9, 1));
        CHECK_PROFILE(rejects(f, Model::AUTO, fullReport, 78));
        f.reset();
        CHECK_PROFILE(isNeutral(a));
        CHECK_PROFILE(f.receive(Model::AUTO, fullReport, 78, 1) && a.model == Model::PS4 &&
                      a.buttons == X);
        CHECK_PROFILE(rejects(f, Model::MINI, switchSignal, 5));
        f.reset();
        CHECK_PROFILE(f.receive(Model::MINI, switchSignal, 5, 1) && a.mode == Mode::UNKNOWN &&
                      !a.confirmed);
        CHECK_PROFILE(f.receive(Model::AUTO, enter, 9, 1) && matchesMini(a, Mode::KEY, 0, A));
    }
#endif
    f.reset();
    CHECK_PROFILE(isNeutral(a));
#undef CHECK_PROFILE
    return 0;
}
