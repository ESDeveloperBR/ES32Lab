#include "SimulatedTransport.h"

static int runTest(unsigned& total) {
    using namespace bench;
    using namespace ProfileTests;
    using J = ES_Joystick;
#define OK(x)                                                                                        \
    do {                                                                                             \
        ++total;                                                                                     \
        if (!(x)) return __LINE__;                                                                   \
    } while (0)
    for (unsigned i = 0; i <= N; ++i)
        addresses[i][5] = uint8_t(i + 1);
    for (unsigned i = 0; i < N; ++i) {
        OK(pads[i].begin() && pads[i].begin());
        OK(pads[i].player() == i + 1 && !pads[i].connected());
        OK(pads[i].playerColor().rgb565() == esjoy::PlayerColor::defaultFor(i + 1).rgb565());
    }
    J extra;
    OK(!extra.begin() && extra.phase() == J::Phase::ERROR);
    OK(initCount == 1 && acl == (N < 2 ? 2 : N) && cb);
    pollPlayers();
    // Open control channels in order, then data channels in reverse order.
    for (unsigned i = 0; i < N; ++i)
        OK(openChannel(i, false));
    pollPlayers();
    for (auto& j : pads)
        OK(j.phase() == J::Phase::CONNECTING);
    OK(!openChannel(N, false));
    OK(!openChannel(N, true));
    for (unsigned i = N; i-- > 0;)
        OK(openChannel(i, true));
    pollPlayers();
    for (auto& j : pads)
        OK(j.phase() == J::Phase::IDENTIFYING);
    OK(!openChannel(0, false) && !openChannel(0, true));
    OK(pads[0].rejected() == 4);
    for (unsigned i = N; i-- > 0;)
        sendButton(i, true);
    pollPlayers();
    for (unsigned i = 0; i < N; ++i) {
        const auto& j = pads[i];
        OK(j.connected() && j.player() == i + 1 && j.deviceId() == i + 1);
        OK(j.model() == (i == miniIndex ? Model::MINI : Model::PS4) && j.pressed(J::BUTTON_BOTTOM));
        OK(j.button1() && j.justPressed(J::BUTTON1) && !j.justReleased(J::BUTTON1));
        OK(!j.button2() && !j.button3() && !j.button4() && !j.start());
        if (i != miniIndex) OK(j.input().l2 == 10 + i && j.input().r2 == 200 - i);
        OK(j.packets() == 1 && j.dropped() == 0);
    }
    nowMs += 150;
    pollPlayers();
    nowMs += 850;
    pollPlayers();
    for (unsigned i = 0; i < N; ++i) {
        OK(tx[i] == (i != miniIndex && ES_JOY_RGB ? 2u : 0u));
        OK(pads[i].button1() && !pads[i].justPressed(J::BUTTON1));
        sendButton(i, false, true);
        pollPlayers();
        OK(!pads[i].button1() && pads[i].justReleased(J::BUTTON1));
        for (unsigned k = 0; k < N; ++k)
            OK(pads[k].pressed(J::BUTTON_BOTTOM) == (k > i));
    }
    if (miniIndex < N) {
        injectPacket(miniIndex, switchPrefix, sizeof(switchPrefix));
        pollPlayers();
        nowMs += 5;
        injectPacket(miniIndex, switchSignal, sizeof(switchSignal));
        pollPlayers();
        OK(pads[miniIndex].mode() == Mode::KEY && !pads[miniIndex].modeConfirmed());
        injectPacket(miniIndex, keyX, sizeof(keyX));
        pollPlayers();
        OK(pads[miniIndex].modeConfirmed() && pads[miniIndex].mode() == Mode::KEY);
    }
    // Interleave 10-byte and 78-byte reports while X stays down on the Mini.
    for (unsigned t = 0; t < 64; ++t) {
        nowMs += 5;
        for (unsigned i = 0; i < N; ++i)
            if (i != miniIndex) sendButton(i, (i + t) % 2, t % 2);
        pollPlayers();
        for (unsigned i = 0; i < N; ++i) {
            OK(pads[i].pressed(J::BUTTON_BOTTOM) == (i == miniIndex || (i + t) % 2));
            OK(!pads[i].dropped() && pads[i].connected());
        }
    }
    for (unsigned i = 0; i < N; ++i) {
        sendButton(i, true);
        pollPlayers();
        OK(pads[i].pressed(J::BUTTON_BOTTOM));
        // A delayed disconnect from the old session must not affect the new one.
        deferCallbacks = true;
        pads[i].disconnect();
        OK(pendingCount == 1);
        sendButton(i, false);
        cb->disconnected(dataId(i), 1);
        pollPlayers();
        OK(!pads[i].connected() && isNeutral(pads[i].input()) && !pads[i].deviceId());
        OK(!pads[i].justReleased(J::BUTTON1) && !pads[i].justPressed(J::BUTTON1));
        OK(openChannel(i, false) && openChannel(i, true));
        pollPlayers();
        sendButton(i, true);
        pollPlayers();
        OK(pads[i].justPressed(J::BUTTON1));
        flushCallbacks();
        pollPlayers();
        OK(pads[i].connected() && pads[i].deviceId() == i + 1 && pads[i].packets() == 1);
        OK(pads[i].pressed(J::BUTTON_BOTTOM));
        for (auto& j : pads)
            OK(j.connected());
        pads[i].disconnect();
        pollPlayers();
        for (unsigned k = 0; k < N; ++k)
            OK(pads[k].connected() == (k != i));
        OK(openChannel(i, false) && openChannel(i, true));
        pollPlayers();
        sendButton(i, true);
        pollPlayers();
        OK(pads[i].connected() && pads[i].deviceId() == i + 1);
    }
    // Overflow one queue only. The final release must still get through.
    for (unsigned i = 0; i < 64; ++i)
        sendButton(N - 1, i != 63);
    for (unsigned i = 0; i < 64; ++i)
        pollPlayers();
    OK(pads[N - 1].dropped() > 0 && !pads[N - 1].pressed(J::BUTTON_BOTTOM));
    for (unsigned i = 0; i + 1 < N; ++i)
        OK(!pads[i].dropped() && pads[i].pressed(J::BUTTON_BOTTOM));
#undef OK
    return 0;
}

int main(int argc, char** argv) {
    using namespace bench;
    miniIndex = argc > 1 ? unsigned(atoi(argv[1])) : N - 1;
    if (miniIndex > N || (!ES_JOY_MINI && miniIndex != N) || (!ES_JOY_PS4 && (miniIndex || N > 1)))
        return 2;
    unsigned total = 0;
    const int error = runTest(total);
    printf("J=%u MINI=%u RGB=%d total=%u error=%d\n", N, miniIndex < N ? miniIndex + 1 : 0,
           ES_JOY_RGB, total, error);
    return error != 0;
}
