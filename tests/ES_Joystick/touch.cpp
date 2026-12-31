#include "SimulatedTransport.h"

namespace {
using namespace bench;
using J = ES_Joystick;
unsigned total = 0;
#define OK(x)                                                                                        \
    do {                                                                                             \
        ++total;                                                                                     \
        if (!(x)) return __LINE__;                                                                   \
    } while (0)

// HID payloads after the Bluetooth transport removes the 0xA1 prefix.
const uint8_t simple[] = {1, 128, 128, 128, 128, 8, 0, 0, 0, 0};
struct Report {
    uint8_t bytes[78] = {0x11, 0x80, 0, 128, 128, 128, 128, 8};

    explicit Report(uint8_t samples = 1) {
        bytes[35] = samples;
        for (unsigned k = 0; k < 4; ++k) {
            bytes[36 + 9 * k] = uint8_t(250 + k);
            bytes[37 + 9 * k] = bytes[41 + 9 * k] = 0x80;
        }
    }

    void contact(unsigned field, uint8_t id, unsigned x, unsigned y, unsigned sample = 0) {
        uint8_t* p = bytes + 37 + 9 * sample + 4 * field;
        p[0] = id;
        p[1] = uint8_t(x);
        p[2] = uint8_t((x >> 8) | (y << 4));
        p[3] = uint8_t(y >> 4);
    }

    void send(unsigned player = 0) const { injectPacket(player, bytes, sizeof(bytes)); }
#if ES_JOY_TOUCH && ES_JOY_PS4
    bool feed(J::Touchpad& t) const { return t.update(bytes, sizeof(bytes)); }
#endif
};

#if ES_JOY_TOUCH && ES_JOY_PS4
bool matches(const J::TouchPoint& p, unsigned id, unsigned x, unsigned y) {
    return p.active && p.id == id && p.x == x && p.y == y;
}

bool empty(const J::Touchpad& t) {
    return !t.count() && !t.point(0).active && !t.point(1).active && !t.samples() && !t.invalid() &&
           !t.clamped();
}

int testFormat() {
    J::Touchpad t;
    Report r;
    OK(empty(t) && !t.point(2).active && !t.point(~0u).active);
    OK(!t.update(nullptr, 78) && !t.update(r.bytes, 0) && !t.update(r.bytes, 77));
    r.bytes[1] = 0;
    OK(!r.feed(t));
    r.bytes[1] = 0x80;
    r.bytes[0] = 1;
    OK(!r.feed(t) && empty(t));
    r.bytes[0] = 0x11;
    r.contact(0, 0, 0, 0);
    r.contact(1, 127, 1919, 941);
    OK(r.feed(t) && t.count() == 2 && t.samples() == 1 && !t.clamped());
    OK(matches(t.point(0), 0, 0, 0) && matches(t.point(1), 127, 1919, 941));
    OK(!r.feed(t) && t.samples() == 2);

    // Missing touch data is not a release. Invalid sample counts cannot index the payload.
    OK(!Report(0).feed(t) && t.count() == 2 && t.samples() == 2);
    OK(!Report(5).feed(t) && !Report(255).feed(t) && t.invalid() == 2);
    OK(t.samples() == 2 && matches(t.point(1), 127, 1919, 941));
    r.contact(0, 0, 4095, 4095);
    r.contact(1, 127, 1920, 410);
    OK(r.feed(t) && t.clamped() == 2 && t.samples() == 3);
    OK(matches(t.point(0), 0, 1919, 941) && matches(t.point(1), 127, 1919, 410));
    r.contact(0, 0, 1234, 942);
    r.contact(1, 0xFF, 4095, 4095); // Inactive, even with stale coordinates.
    OK(r.feed(t) && t.clamped() == 3 && matches(t.point(0), 0, 1234, 941) && t.count() == 1);
    OK(t.update(simple, sizeof(simple)) && empty(t));
    OK(!t.update(simple, sizeof(simple)));
    OK(r.feed(t) && !Report(5).feed(t));
    t.reset();
    OK(empty(t));
    return 0;
}

int testTracking() {
    J::Touchpad t;
    Report r;
    r.contact(0, 7, 100, 200);
    r.contact(1, 9, 1600, 600);
    OK(r.feed(t) && t.count() == 2);
    r.contact(0, 9, 1600, 600);
    r.contact(1, 7, 100, 200);
    OK(!r.feed(t) && matches(t.point(0), 7, 100, 200) && matches(t.point(1), 9, 1600, 600));
    // Distinct IDs take precedence over distance, even when the fingers cross.
    r.contact(0, 9, 120, 220);
    r.contact(1, 7, 1610, 620);
    OK(r.feed(t) && matches(t.point(0), 7, 1610, 620) && matches(t.point(1), 9, 120, 220));
    r.contact(1, 0x87, 0, 0);
    OK(r.feed(t) && t.count() == 1 && !t.point(0).active && matches(t.point(1), 9, 120, 220));
    r.contact(0, 9, 140, 230);
    OK(r.feed(t) && matches(t.point(1), 9, 140, 230));
    r.contact(0, 8, 140, 230);
    r.contact(1, 9, 150, 240);
    OK(r.feed(t) && matches(t.point(0), 8, 140, 230) && matches(t.point(1), 9, 150, 240));
    OK(Report().feed(t) && !t.count() && !Report().feed(t));

    // The tested clone occasionally reports the same ID for both fingers.
    r.contact(0, 4, 900, 100);
    r.contact(1, 4, 900, 850);
    OK(r.feed(t) && t.count() == 2);
    r.contact(0, 4, 910, 820);
    r.contact(1, 4, 890, 115);
    OK(r.feed(t) && matches(t.point(0), 4, 890, 115) && matches(t.point(1), 4, 910, 820));
    r.contact(1, 0x84, 0, 0);
    OK(r.feed(t) && !t.point(0).active && matches(t.point(1), 4, 910, 820));
    r.contact(0, 5, 910, 820);
    OK(r.feed(t) && matches(t.point(0), 5, 910, 820) && !t.point(1).active);
    return 0;
}

int testHistory() {
    J::Touchpad t;
    Report burst(4);
    burst.contact(0, 1, 123, 456, 0);
    burst.contact(1, 2, 789, 321, 0);
    burst.contact(0, 2, 755, 350, 1);
    burst.contact(1, 2, 707, 387, 2);
    burst.contact(0, 2, 680, 410, 3);
    OK(burst.feed(t) && t.samples() == 4 && t.count() == 1);
    OK(!t.point(0).active && matches(t.point(1), 2, 680, 410));
    // update() compares the final state with the state before this entire report.
    Report returnTrip(2);
    returnTrip.contact(0, 2, 800, 430, 0);
    returnTrip.contact(0, 2, 680, 410, 1);
    OK(!returnTrip.feed(t) && t.samples() == 6 && matches(t.point(1), 2, 680, 410));
    returnTrip.contact(0, 0x82, 0, 0, 1);
    OK(returnTrip.feed(t) && !t.count() && t.samples() == 8);
    return 0;
}
#endif

int testSessions() {
    miniIndex = N;
    for (unsigned i = 0; i < N; ++i) {
        addresses[i][5] = uint8_t(i + 1);
        auto& pad = pads[i];
        OK(pad.begin() && pad.update());
        OK(openChannel(i, false) && openChannel(i, true) && pad.update());
        Report(0).send(i);
        OK(pad.update() && pad.model() == J::Model::PS4 && !pad.pressed(J::TOUCHPAD));
    }
    auto& first = pads[0];
    Report r;
    r.contact(0, 12, 321, 432);
    r.send();
#if ES_JOY_TOUCH && ES_JOY_PS4
    OK(first.update() && matches(first.touch().point(0), 12, 321, 432));
    OK(!first.pressed(J::TOUCHPAD) && first.touch().samples() == 1);
    r.send();
    OK(!first.update() && first.touch().samples() == 2);
    r.contact(0, 12, 345, 432);
    r.send();
    OK(first.update() && matches(first.touch().point(0), 12, 345, 432));
    Report(0).send();
    OK(!first.update() && first.touch().count() == 1 && first.touch().samples() == 3);
#else
    OK(!first.update() && !first.pressed(J::TOUCHPAD));
#endif

    // The physical click is a normal button in both builds.
    r.bytes[9] = 2;
    r.send();
    OK(first.update() && first.justPressed(J::TOUCHPAD));
    r.send();
    OK(!first.update() && first.pressed(J::TOUCHPAD) && !first.justPressed(J::TOUCHPAD));
    r.bytes[9] = 0;
    r.send();
    OK(first.update() && first.justReleased(J::TOUCHPAD));
#if ES_JOY_TOUCH && ES_JOY_PS4
    OK(first.touch().count() == 1 && matches(first.touch().point(0), 12, 345, 432));
    injectPacket(0, simple, sizeof(simple));
    OK(first.update() && empty(first.touch()));
    r.send();
    OK(first.update() && first.touch().count() == 1);
#if ES_JOY_PLAYERS > 1
    OK(empty(pads[1].touch()));
    Report second;
    second.contact(1, 12, 1800, 650);
    second.send(1);
    OK(pads[1].update() && matches(pads[1].touch().point(0), 12, 1800, 650));
    OK(matches(first.touch().point(0), 12, 345, 432) && first.touch().samples() == 1);
#endif
#endif
    // Reconnect between polls, leaving a report pending on the old link.
    r.send();
    cb->disconnected(dataId(0), 1);
    OK(openChannel(0, false) && openChannel(0, true) && first.update());
    OK(!first.queueCount() && !first.packets() && !first.pressed(J::TOUCHPAD));
#if ES_JOY_TOUCH && ES_JOY_PS4
    OK(empty(first.touch()));
#if ES_JOY_PLAYERS > 1
    OK(matches(pads[1].touch().point(0), 12, 1800, 650) && pads[1].touch().samples() == 1);
#endif
#endif
    Report click(0);
    click.bytes[9] = 2;
    click.send();
    OK(first.update() && first.justPressed(J::TOUCHPAD));
#if ES_JOY_TOUCH && ES_JOY_PS4
    OK(empty(first.touch()));
#endif
    return 0;
}

int runTest() {
#if ES_JOY_TOUCH && ES_JOY_PS4
    if (int error = testFormat()) return error;
    if (int error = testTracking()) return error;
    if (int error = testHistory()) return error;
#endif
    return testSessions();
}
} // namespace

int main() {
    const int error = runTest();
    printf("Touch J=%u enabled=%d total=%u error=%d\n", N, ES_JOY_TOUCH, total, error);
    return error != 0;
}
