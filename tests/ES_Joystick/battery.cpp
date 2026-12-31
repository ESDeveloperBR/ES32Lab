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

bool matches(const J& pad, int percent, bool cable = false, bool charging = false, bool full = false) {
    const J::Battery b = pad.battery();
    return b.available() == (percent >= 0) && b.percent == percent && pad.batteryLevel() == percent &&
           b.cableConnected == cable && b.charging == charging && b.full == full;
}

int testBattery() {
    static_assert(N == 2, "This test needs two independent PS4 sessions");
    miniIndex = N;
    for (unsigned i = 0; i < N; ++i) {
        auto& pad = pads[i];
        addresses[i][5] = uint8_t(i + 2); // Leave bonded address 1 for the Mini.
        OK(matches(pad, -1));
        OK(pad.begin() && pad.update());
        OK(openChannel(i, false) && openChannel(i, true) && pad.update());
        OK(matches(pad, -1));
    }

    // Offsets start at report ID 0x11. X remains down through the entire sweep.
    auto& first = pads[0];
    auto& second = pads[1];
    uint8_t report[78] = {0x11, 0x80, 0, 128, 128, 128, 128, 0x28};
    report[32] = 0x1B;
    injectPacket(1, report, sizeof(report));
    OK(second.update() && matches(second, 100, true, false, true));
    OK(matches(first, -1));
    report[32] = 0x05;
    injectPacket(0, report, sizeof(report));
    OK(first.update() && first.justPressed(J::BUTTON1) && matches(first, 55));

    // Includes accessory flags, reserved codes and the charging/full distinction at 100%.
    constexpr int levels[] = {5, 15, 25, 35, 45, 55, 65, 75, 85, 95, 100, -1, -1, -1, -1, -1};
    for (unsigned raw = 0; raw <= 255; ++raw) {
        const unsigned code = raw & 15;
        const bool cable = (raw & 0x10) != 0;
        const bool full = cable && code == 11;
        const auto before = first.packets();
        report[32] = uint8_t(raw);
        injectPacket(0, report, sizeof(report));
        OK(!first.update() && first.packets() == before + 1);
        OK(matches(first, full ? 100 : levels[code], cable, cable && code <= 10, full));
        OK(first.button1() && !first.justPressed(J::BUTTON1) && !first.justReleased(J::BUTTON1));
    }

    // A batch exposes the status of each accepted report, in order.
    report[32] = 0x1A;
    injectPacket(0, report, sizeof(report));
    report[32] = 0x02;
    injectPacket(0, report, sizeof(report));
    unsigned calls = 0;
    bool valid = true;
    const auto count = first.updateBatch(2, [&](const J& pad, J::BatchEvent event) {
        valid = valid && event == J::BatchEvent::REPORT &&
                (calls == 0 ? matches(pad, 100, true, true) : matches(pad, 25));
        ++calls;
    });
    OK(valid && calls == 2 && count == 2);

    // A malformed packet must not overwrite the accepted reading.
    const auto before = first.packets();
    report[32] = 0x1B;
    injectPacket(0, report, sizeof(report) - 1);
    report[1] = 0;
    injectPacket(0, report, sizeof(report));
    report[1] = 0x80;
    report[7] = 9; // Invalid hat.
    injectPacket(0, report, sizeof(report));
    for (unsigned i = 0; i < 3; ++i)
        OK(!first.update() && first.packets() == before && matches(first, 25));

    // A valid basic report, on the other hand, has no battery field.
    const uint8_t simple[] = {1, 128, 128, 128, 128, 0x28, 0, 0, 0, 0};
    injectPacket(0, simple, sizeof(simple));
    OK(!first.update() && first.packets() == before + 1 && matches(first, -1));
    report[7] = 8;
    injectPacket(0, report, sizeof(report));
    OK(first.update() && first.justReleased(J::BUTTON1) && matches(first, 100, true, false, true));

    // Do not carry a queued sample over to the next device in the same slot.
    report[32] = 0x03;
    injectPacket(0, report, sizeof(report));
    cb->disconnected(dataId(0), 1);
    OK(first.update() && !first.queueCount() && !first.connected() && matches(first, -1));
    miniIndex = 0;
    addresses[0][5] = 1;
    OK(openChannel(0, false) && openChannel(0, true) && first.update());
    sendButton(0, true);
    OK(first.update() && first.model() == J::Model::MINI && matches(first, -1));
    OK(matches(second, 100, true, false, true));
    return 0;
}
} // namespace

int main() {
    const int error = testBattery();
    printf("PS4 battery total=%u error=%d\n", total, error);
    return error != 0;
}
