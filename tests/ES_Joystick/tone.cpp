#define TEST_PS4_OUTPUTS 1
#define TEST_PS4_TONE 1
#include "SimulatedTransport.h"
#include "controllers/PS4/Tone.cpp"

namespace {
using namespace bench;
using namespace esjoy::detail;
using J = ES_Joystick;
unsigned total;
#define CHECK(expr)                                                                                \
    do {                                                                                           \
        if (!(expr)) {                                                                             \
            printf("Speaker test failed at line %d\n", __LINE__);                                  \
            return 1;                                                                              \
        }                                                                                          \
        ++total;                                                                                   \
    } while (0)

bool connect(unsigned slot) {
    if (!openChannel(slot, false) || !openChannel(slot, true)) return false;
    pads[slot].update();
    sendButton(slot, false);
    pads[slot].update();
    return pads[slot].connected();
}

#if ES_JOY_PS4 && ES_JOY_TONE
bool tick(unsigned i = 0) {
    nowMs += 8;
    return speakers[i]->tick();
}

bool packet(unsigned i, bool enabled, int sequence = -1) {
    const auto* p = lastReport[i];
    const int n = sequence < 0 ? 79 : 335;
    if (lastLength[i] != n || p[0] != 0xA2 || p[1] != (sequence < 0 ? 0x11 : 0x15) ||
        p[2] != 0xC8 || p[3] != (sequence >= 0 ? 0xA8 : enabled ? 0xA0 : 0) ||
        p[22] || p[23] || p[24] || p[25] != (enabled ? 42 : 0)) return false;
    if (sequence >= 0 && (p[79] + (p[80] << 8) != sequence || p[81] != 2 ||
        p[82] != 0x9C || p[194] != 0x9C)) return false;
    uint32_t crc = 0xFFFFFFFFu;
    for (int k = 0; k < n; ++k) {
        crc ^= p[k];
        for (int b = 0; b < 8; ++b)
            crc = (crc >> 1) ^ (crc & 1 ? 0xEDB88320u : 0);
    }
    return crc == 0xDEBB20E3u;
}
#endif

int test() {
    auto& j = pads[0];
    CHECK(!j.tone(1000, 200) && !j.toneActive() && !j.noTone());
    miniIndex = ES_JOY_PS4 ? N : 0;
    for (unsigned i = 0; i < N; ++i) {
        addresses[i][5] = i + 1;
        if (!pads[i].begin()) return 1;
    }
    pollPlayers();
#if ES_JOY_TCQI
    nowMs += 500;
    j.update();
    advertise("TCQI");
    endBleScan();
    j.update();
    CHECK(j.connected() && j.model() == J::Model::TCQI);
    CHECK(!j.tone(1000, 200) && !j.toneActive() && !j.noTone());
    closeBle();
    j.update();
#endif
    CHECK(connect(0));
#if !ES_JOY_PS4 || !ES_JOY_TONE
    CHECK(!j.tone(1000, 200) && !j.noTone() && !j.toneActive());
#else
    CHECK(j.noTone() && !taskCount);
    CHECK(!j.tone(0, 200) && !j.tone(99, 200) && !j.tone(4001, 200));
    CHECK(!j.tone(1000, 0) && !j.tone(1000, 2001) && !taskCount);
    failTask = true;
    CHECK(!j.tone(1000, 200) && !j.toneActive() && !taskCount);
    failTask = false;
    CHECK(j.tone(1000, 200) && j.toneActive() && taskCount == 1);
    CHECK(tick() && packet(0, true));
    const auto before = tx[0];
    for (int k = 0; k < 3; ++k) tick();
    CHECK(tx[0] == before);
    // Two silent pairs, 25 pairs of 200 ms PCM and eight pairs to drain.
    bool ordered = true;
    for (int pair = 0; pair < 35; ++pair) {
        ordered &= tick() && packet(0, true, 2 * pair);
        if (pair == 26) ordered &= j.toneActive();
        if (pair == 27) ordered &= !j.toneActive();
    }
    CHECK(ordered);
    CHECK(tick() && packet(0, false) && !j.toneActive());
    CHECK(!tick() && !slots[0].outputs.streaming);

    // A manual stop affects only the speaker. All normal outputs resume.
    CHECK(j.tone(800, 1800) && taskCount == 1 && tick());
    for (int k = 0; k < 6; ++k) tick();
    CHECK(packet(0, true, 4));
#if ES_JOY_RGB && ES_JOY_VIBRATION
    CHECK(j.setRGB(10, 20, 30) && j.vibrate(150, 180, 360));
    j.update();
    CHECK(tick() && packet(0, true, 6));
    const auto& report = lastReport[0];
    CHECK(report[4] == 0xF3 && report[7] == 180 && report[8] == 150 &&
          report[9] == 10 && report[10] == 20 && report[11] == 30);
#endif
    CHECK(j.noTone() && !j.toneActive() && tick() && packet(0, false));
#if ES_JOY_RGB && ES_JOY_VIBRATION
    CHECK(report[7] == 180 && report[8] == 150 && report[10] == 20);
    CHECK(j.stopVibration() && !report[7] && !report[8]);
#endif
    CHECK(!tick());

    // Replace during warmup. The first packet must contain only the new tone.
    CHECK(j.tone(100, 2000) && tick() && j.tone(4000, 1));
    for (int k = 0; k < 5; ++k) tick();
    deferCallbacks = true;
    CHECK(tick() && pendingCount == 1 && j.toneActive());
    CHECK(tick() && pendingCount == 1);
    flushCallbacks();
    CHECK(packet(0, true, 4));
    CHECK(tick() && !j.toneActive());
    CHECK(j.noTone() && tick() && packet(0, false));
    CHECK(!tick());

    // A stop issued before the callback runs discards that unsent sound.
    auto count = tx[0];
    deferCallbacks = true;
    CHECK(j.tone(500, 400) && tick() && pendingCount == 1);
    CHECK(j.noTone());
    flushCallbacks();
    CHECK(!tick() && tx[0] == count);

    failNextAllocation = true;
    CHECK(j.tone(1000, 200) && tick() && tx[0] == count);
    CHECK(tick() && packet(0, true) && tx[0] == count + 1);
    sendResult = 0;
    for (int k = 0; k < 14; ++k) tick();
    CHECK(!j.toneActive() && !slots[0].outputs.streaming && !tick());
    sendResult = 1;

    // A queued callback can be lost before the Bluetooth task starts it.
    // The timed-out ticket must not claim the retry's buffer when it arrives late.
    count = tx[0];
    deferCallbacks = true;
    CHECK(j.tone(780, 1000) && tick() && pendingCount == 1);
    for (int k = 0; k < 4; ++k) tick();
    CHECK(pendingCount == 1 && tx[0] == count && j.toneActive());
    CHECK(tick() && pendingCount == 2); // 40 ms
    const auto stale = pending[0];
    pending[0] = pending[1];
    pendingCount = 1;
    stale.fn(stale.arg);
    CHECK(tx[0] == count && !slots[0].outputs.streaming);
    flushCallbacks();
    CHECK(tx[0] == count + 1 && packet(0, true));

    // The first useful pair is accepted with congestion. A release on the
    // control channel cannot unblock audio on the interrupt channel.
    for (int k = 0; k < 5; ++k) tick();
    CHECK(packet(0, true, 2) && cb->congestion);
    sendResult = 2;
    CHECK(tick() && packet(0, true, 4));
    cb->congestion(dataId(0), 1);
    sendResult = 1;
    count = tx[0];
    cb->congestion(controlId(0), 0);
    for (int k = 0; k < 4; ++k) tick();
    CHECK(j.toneActive() && tx[0] == count);
    cb->congestion(dataId(0), 0);
    CHECK(tick() && tx[0] == count + 1 && packet(0, true, 6));
    CHECK(tick() && tx[0] == count + 2 && packet(0, true, 8));

    // Backpressure after the last silent pair still applies to Disable.
    CHECK(j.noTone() && tick() && packet(0, false) && !tick());
    CHECK(j.tone(900, 8) && tick());
    for (int k = 0; k < 13; ++k) tick();
    sendResult = 2;
    CHECK(tick() && packet(0, true, 20) && !j.toneActive());
    cb->congestion(dataId(0), true);
    count = tx[0];
    for (int k = 0; k < 10; ++k) tick();
    CHECK(count == tx[0] && slots[0].outputs.streaming);
    cb->congestion(dataId(0), false);
    sendResult = 1;
    CHECK(tick() && packet(0, false) && tx[0] == count + 1 && !tick());
    CHECK(j.tone(660, 200) && tick());

    // Drop all three Disable callbacks. The output gate must reopen even if
    // no Bluetooth callback runs. Late callbacks must have no side effects.
    count = tx[0];
    deferCallbacks = true;
    CHECK(j.noTone() && tick() && pendingCount == 1);
    for (int k = 0; k < 15; ++k) tick();
    CHECK(pendingCount == 3 && !slots[0].outputs.streaming && !tick());
    flushCallbacks();
    CHECK(tx[0] == count && !j.toneActive());
#if ES_JOY_RGB && ES_JOY_VIBRATION
    CHECK(j.setRGB(42, 25, 11) && j.vibrate(70, 90, 400));
    j.update();
    CHECK(tx[0] > count && lastLength[0] == 79 && report[7] == 90 && report[8] == 70 &&
          report[9] == 42 && report[10] == 25 && report[11] == 11);
    CHECK(j.stopVibration() && !report[7] && !report[8]);
#endif

    // A missing release must not park the speaker forever. After the
    // congestion budget expires a new tone must be usable on the same link.
    CHECK(j.tone(780, 1000) && tick() && packet(0, true));
    for (int k = 0; k < 5; ++k) tick();
    sendResult = 2;
    CHECK(tick() && packet(0, true, 4));
    cb->congestion(dataId(0), 1);
    sendResult = 1;
    count = tx[0];
    for (int k = 0; k < 6; ++k) tick();
    CHECK(j.toneActive() && tx[0] == count);
    for (int k = 0; k < 24; ++k) tick();
    CHECK(!j.toneActive() && !slots[0].outputs.streaming && !tick());
    cb->congestion(dataId(0), 0);
    CHECK(j.tone(660, 200) && tick() && packet(0, true));
    CHECK(j.noTone() && tick() && packet(0, false) && !tick());

#if ES_JOY_PLAYERS > 1
    auto& other = pads[1];
    CHECK(connect(1) && other.tone(500, 400) && tick(1));
    CHECK(j.tone(1000, 200) && tick() && taskCount == 2);
    cb->congestion(dataId(0), true);
    count = tx[0];
    for (int k = 0; k < 5; ++k) {
        tick();
        speakers[1]->tick(); // Both players share the same 8 ms clock.
    }
    CHECK(tx[0] == count && j.toneActive() && packet(1, true, 4));
    CHECK(j.noTone() && tick() && !j.toneActive() && other.toneActive());
    cb->congestion(dataId(0), false);
    CHECK(tick() && packet(0, false) && !tick());
    CHECK(other.noTone() && tick(1) && packet(1, false));
#endif
    CHECK(j.tone(1000, 200) && tick());
    for (int k = 0; k < 6; ++k) tick();
    deferCallbacks = true;
    CHECK(tick() && pendingCount == 1);
    count = tx[0];
    cb->congestion(dataId(0), true);
    cb->disconnected(dataId(0), 1);
    CHECK(!slots[0].audioCongested);
    j.update();
    CHECK(!j.toneActive() && !j.connected());
    flushCallbacks();
    CHECK(!tick() && tx[0] == count);
    CHECK(connect(0) && !j.toneActive());
    CHECK(j.tone(1500, 400) && tick() && packet(0, true));
    j.disconnect();
    CHECK(packet(0, false) && !lastReport[0][7] && !lastReport[0][8]);
    CHECK(!tick() && !j.toneActive());
#endif
    return 0;
}
} // namespace

int main() {
    if (test()) return 1;
    printf("Speaker J=%u PS4=%d tone=%d total=%u\n", bench::N, ES_JOY_PS4, ES_JOY_TONE, total);
}
