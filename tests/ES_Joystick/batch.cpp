#include "SimulatedTransport.h"
#include <initializer_list>

namespace {
using namespace bench;
using J = ES_Joystick;
using Event = J::BatchEvent;
using Phase = J::Phase;
unsigned total = 0;
#define OK(x)                                                                                        \
    do {                                                                                             \
        ++total;                                                                                     \
        if (!(x)) return __LINE__;                                                                   \
    } while (0)

// Session changes are observable even with data waiting. They must end the
// batch without consuming a packet or synthesizing a release from the old pad.
bool session(J& j, Phase phase, size_t queued = 0) {
    unsigned calls = 0;
    bool valid = false;
    const size_t n = j.updateBatch(8, [&](const J& pad, Event event) {
        ++calls;
        valid = &pad == &j && event == Event::SESSION && pad.phase() == phase && !pad.packets() &&
                !pad.button1() && !pad.justPressed(J::BUTTON1) && !pad.justReleased(J::BUTTON1);
    });
    return valid && calls == 1 && n == 0 && j.queueCount() == queued;
}

enum B1 { Idle, Press, Hold, Release };
bool reports(J& j, size_t limit, std::initializer_list<B1> expected) {
    const auto before = j.packets();
    size_t calls = 0;
    bool valid = true;
    const size_t n = j.updateBatch(limit, [&](const J& pad, Event event) {
        ++calls;
        if (calls > expected.size() || &pad != &j || event != Event::REPORT || !pad.connected()) {
            valid = false;
            return;
        }
        const B1 state = expected.begin()[calls - 1];
        valid = valid && pad.packets() == before + calls &&
                pad.button1() == (state == Press || state == Hold) &&
                pad.justPressed(J::BUTTON1) == (state == Press) &&
                pad.justReleased(J::BUTTON1) == (state == Release);
    });
    return valid && n == expected.size() && calls == n && j.packets() == before + n;
}

template <typename Send>
int testBurst(J& j, Send send) {
    const auto drops = j.dropped();
    const auto peak = j.queuePeak();
    // Two complete taps arrive during the same simulated millisecond.
    send(true);
    send(false);
    send(true);
    send(false);
    OK(j.queueCount() == 4 && j.queuePeak() == (peak < 4 ? 4 : peak));
    OK(reports(j, 0, {}) && j.queueCount() == 4);
    OK(reports(j, 2, {Press, Release}) && j.queueCount() == 2);
    OK(reports(j, 2, {Press, Release}) && !j.queueCount());
    OK(reports(j, 2, {}));

    // Identical states still count as reports, with no duplicate edges.
    send(true);
    send(true);
    send(false);
    send(false);
    OK(reports(j, 8, {Press, Hold, Release, Idle}));
    OK(!j.queueCount() && j.dropped() == drops);
    send(true);
    OK(j.update() && j.justPressed(J::BUTTON1));
    send(false);
    OK(reports(j, 0, {}) && j.justPressed(J::BUTTON1) && j.queueCount() == 1);
    OK(reports(j, 1, {Release}));

    // Overflow must discard the three oldest samples, retaining every tap.
    for (unsigned i = 0; i < 3; ++i)
        send(false);
    for (unsigned i = 0; i < 12; ++i) {
        send(true);
        send(false);
    }
    OK(j.queueCount() == 24 && j.queuePeak() == 24);
    for (unsigned i = 0; i < 12; ++i)
        OK(reports(j, 2, {Press, Release}) && j.queueCount() == 22 - 2 * i);
    OK(j.dropped() == drops + 3 && j.queuePeak() == 24);
    return 0;
}

#if ES_JOY_TCQI
int testBle(J& j) {
    nowMs += 500;
    OK(reports(j, 1, {}) && bleScanning);
    advertise("TCQI");
    endBleScan();
    OK(session(j, Phase::CONNECTED) && j.model() == J::Model::TCQI);
    if (int error = testBurst(j, [](bool down) { sendBleKey(down ? 0x28 : 0); })) return error;
    sendBleKey(0x28, 1); // Wrong HID report ID.
    sendBleKey(0x28);
    sendBleKey(0);
    OK(reports(j, 2, {Press}) && j.queueCount() == 1);
    closeBle();
    OK(session(j, Phase::SEARCHING));
    OK(j.queuePeak() == 24 && j.dropped() == 3);
    return 0;
}
#endif

int runTest() {
    Print diagnostic;
    miniIndex = N == 1 ? N : N - 1;
    for (unsigned i = 0; i < N; ++i) {
        addresses[i][5] = uint8_t(i + 1);
        auto& j = pads[i];
        OK(j.begin(&diagnostic) && j.player() == i + 1);
        OK(j.queueCapacity() == 24 && !j.queueCount() && !j.queuePeak() && !j.dropped());
        OK(reports(j, 0, {}));
        OK(session(j, Phase::SEARCHING));
    }
    auto& first = pads[0];
#if ES_JOY_TCQI
    if (int error = testBle(first)) return error;
#endif
    // Leave different numbers of reports pending for each player.
    for (unsigned i = 0; i < N; ++i) {
        auto& j = pads[i];
        OK(openChannel(i, false) && session(j, Phase::CONNECTING));
        OK(openChannel(i, true));
        sendButton(i, false);
        OK(session(j, Phase::IDENTIFYING, 1));
        for (unsigned k = 0; k < i; ++k)
            sendButton(i, true);
    }
    OK(reports(first, 1, {Idle}) && first.model() == J::Model::PS4);
    if (int error = testBurst(first, [](bool down) { sendButton(0, down); })) return error;

    // Invalid payloads use the raw packet budget but cannot issue REPORT.
    const uint8_t bad[] = {1};
    injectPacket(0, bad, sizeof(bad));
    sendButton(0, true);
    injectPacket(0, bad, sizeof(bad));
    sendButton(0, false);
    OK(first.queueCount() == 4);
    OK(reports(first, 2, {Press}) && first.queueCount() == 2);
    OK(reports(first, 1, {}) && first.button1() && first.queueCount() == 1);
    OK(reports(first, 1, {Release}));

    // Reconnect between polls, while B1 is held and its old release is queued.
    sendButton(0, true);
    sendButton(0, false);
    OK(reports(first, 1, {Press}) && first.queueCount() == 1);
    // The Bluetooth task publishes a new generation just before SEARCHING.
    // A poll in the middle of teardown must not report a phantom IDENTIFYING.
    auto& slot = esjoy::detail::slots[0];
    slot.closing = true;
    ++slot.generation;
    unsigned transitions = 0;
    OK(first.updateBatch(12, [&](const J&, Event) { ++transitions; }) == 0);
    OK(!transitions && first.phase() == Phase::CONNECTED && first.button1());
    OK(!first.update() && first.queueCount() == 1);
    slot.closing = false;
    cb->disconnected(dataId(0), 1);
    OK(!first.queueCount() && openChannel(0, false) && openChannel(0, true));
    sendButton(0, true);
    OK(session(first, Phase::IDENTIFYING, 1));
    OK(reports(first, 8, {Press}) && !first.queueCount());
    OK(first.queuePeak() == 24 && first.dropped() == (ES_JOY_TCQI ? 6u : 3u));

    for (unsigned i = 1; i < N; ++i) {
        auto& j = pads[i];
        OK(j.queueCount() == i + 1 && j.queuePeak() == i + 1 && !j.dropped());
        OK(reports(j, 2, {Idle, Press}) && j.queueCount() == i - 1);
        for (unsigned k = 1; k < i; ++k)
            OK(reports(j, 1, {Hold}));
        OK(!j.queueCount() && j.button1() && first.button1() && first.packets() == 1);
    }
    if (N > 1) {
        // Replay GAME and KEY in J4 while J1 keeps holding X. KEY reports may
        // carry both the direction and a media button. Only a new edge counts.
        auto& mini = pads[miniIndex];
        sendButton(miniIndex, true);
        sendButton(miniIndex, false);
        OK(reports(mini, 12, {Hold, Release}) && mini.mode() == J::Mode::GAME);
        const uint8_t right[] = {3, 0xB4, 0, 0, 0};
        const uint8_t rightX[] = {3, 0xB4, 0, 0xEA, 0};
        const uint8_t idle[] = {3, 0, 0, 0, 0};
        injectPacket(miniIndex, right, sizeof(right));
        injectPacket(miniIndex, rightX, sizeof(rightX));
        injectPacket(miniIndex, rightX, sizeof(rightX));
        injectPacket(miniIndex, right, sizeof(right));
        OK(reports(mini, 12, {Idle, Press, Hold, Release}));
        OK(mini.mode() == J::Mode::KEY && mini.right());
        for (unsigned k = 0; k < 2; ++k) {
            injectPacket(miniIndex, rightX, sizeof(rightX));
            injectPacket(miniIndex, right, sizeof(right));
        }
        injectPacket(miniIndex, idle, sizeof(idle));
        OK(reports(mini, 12, {Press, Release, Press, Release, Idle}));
        OK(!mini.right() && mini.queuePeak() == 5 && !mini.dropped());
        OK(first.button1() && first.packets() == 1);
    }
    // End the Classic session while the very first decoded report is being
    // logged, before it can reach the consumer. No stale B1 or second SESSION.
    cb->disconnected(dataId(0), 1);
    OK(session(first, Phase::SEARCHING));
    OK(openChannel(0, false) && openChannel(0, true));
    OK(session(first, Phase::IDENTIFYING));
    sendButton(0, true);
    diagnostic.onPrint = [](const char* format) {
        if (strstr(format, "Ativo")) cb->disconnected(dataId(0), 1);
    };
    OK(session(first, Phase::SEARCHING));
    diagnostic.onPrint = nullptr;
    OK(reports(first, 12, {}) && !first.connected() && !first.deviceId());
    return 0;
}
} // namespace

int main() {
    const int error = runTest();
    printf("Batch J=%u BLE=%d total=%u error=%d\n", N, ES_JOY_TCQI, total, error);
    return error != 0;
}
