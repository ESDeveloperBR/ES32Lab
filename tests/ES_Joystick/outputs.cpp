#define TEST_PS4_OUTPUTS 1
#include "SimulatedTransport.h"

namespace {
using namespace bench;
using J = ES_Joystick;
using Color = J::Color;
unsigned total;
#define OK(x)                                                                                        \
    do {                                                                                             \
        ++total;                                                                                     \
        if (!(x)) return __LINE__;                                                                   \
    } while (0)

// Check the standard 79-byte output at L2CAP, independently of the packet builder.
// The reflected CRC-32 residue includes the four transmitted check bytes.
bool matches(unsigned i, uint8_t left, uint8_t right, const Color* color) {
    const auto& p = lastReport[i];
    uint8_t expected[75] = {0xA2, 0x11, 0xC8, 0, uint8_t(color ? 3 : 1), 0, 0, right, left};
    if (color) {
        expected[9] = color->r;
        expected[10] = color->g;
        expected[11] = color->b;
    }
    if (!tx[i] || memcmp(expected, p, sizeof(expected))) return false;
    static const uint32_t table[16] = {
        0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu,
        0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
        0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu,
        0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu};
    uint32_t crc = 0xFFFFFFFFu;
    for (const auto byte : p) {
        crc ^= byte;
        crc = (crc >> 4) ^ table[crc & 15];
        crc = (crc >> 4) ^ table[crc & 15];
    }
    return crc == 0xDEBB20E3u;
}

bool identify(unsigned i) {
    auto& j = pads[i];
    if (!openChannel(i, false) || !openChannel(i, true)) return false;
    j.update();
    if (j.connected() || j.setRGB(1, 2, 3) || j.vibrate(50, 50)) return false;
    sendButton(i, false);
    j.update();
    return j.connected() && j.model() == (i == miniIndex ? J::Model::MINI : J::Model::PS4);
}

void batch(J& j) {
    j.updateBatch(12, [](const J&, J::BatchEvent) {});
}

int runTest() {
    auto& j = pads[0];
    miniIndex = ES_JOY_PS4 ? N : 0;
    OK(!j.vibrate(1, 2) && !j.stopVibration() && !j.setRGB(1, 2, 3));
    for (unsigned i = 0; i < N; ++i) {
        addresses[i][5] = uint8_t(i + 1);
        OK(pads[i].begin());
    }
    pollPlayers();
    OK(!j.vibrate(1, 2) && !j.stopVibration());
#if ES_JOY_TCQI
    // A connected BLE remote must reject all PS4-specific commands.
    nowMs += 500;
    j.update();
    OK(bleScanning);
    advertise("TCQI");
    endBleScan();
    j.update();
    OK(j.connected() && j.model() == J::Model::TCQI);
    OK(!j.vibrate(255, 255) && !j.stopVibration() && !j.setRGB(1, 2, 3));
    closeBle();
    j.update();
    OK(!j.connected() && !tx[0]);
#endif
    OK(identify(0));
#if !ES_JOY_PS4
    OK(!j.vibrate(200, 150) && !j.stopVibration());
    OK(!j.setRGB(10, 21, 32) && !j.autoRGB());
    nowMs += 1000;
    batch(j);
    OK(!tx[0] && j.connected());
#else
    const auto player = j.playerColor();
    const Color* light = ES_JOY_RGB ? &player : nullptr;
    OK(!j.setRGB(1, 2, 3, 4));
    nowMs += 149;
    batch(j);
    OK(!tx[0]);
    ++nowMs;
    j.update();
#if ES_JOY_RGB
    OK(tx[0] == 1 && matches(0, 0, 0, light));
#else
    OK(!tx[0] && !j.autoRGB() && !j.setRGB(0, 0, 0));
#endif

#if ES_JOY_VIBRATION
    // A scheduled color repeat must preserve both motors and their deadline.
    OK(j.vibrate(120, 55, 1600));
    j.update();
    OK(matches(0, 120, 55, light));
    const unsigned beforeRepeat = tx[0];
    nowMs += 850;
    batch(j);
    OK(tx[0] == beforeRepeat + (ES_JOY_RGB ? 1u : 0u) && matches(0, 120, 55, light));
#if ES_JOY_RGB
    const Color manual{6, 36, 150};
    light = &manual;
    OK(j.setRGB(manual.r, manual.g, manual.b));
#endif
    sendButton(0, true);
    j.update();
    OK(j.justPressed(J::BUTTON1) && matches(0, 120, 55, light));
    nowMs += 749;
    batch(j);
    OK(matches(0, 120, 55, light));
    ++nowMs;
    batch(j);
    OK(matches(0, 0, 0, light));

    // Starting a new pulse must invalidate old stop retries.
    OK(j.vibrate(0, 255));
    j.update();
    OK(matches(0, 0, 255, light));
    nowMs += 299;
    j.update();
    OK(matches(0, 0, 255, light));
    ++nowMs;
    j.update();
    OK(matches(0, 0, 0, light));

    OK(j.vibrate(255, 0, 65535));
    batch(j);
    nowMs += 1999;
    j.update();
    OK(matches(0, 255, 0, light));
    ++nowMs;
    j.update();
    OK(matches(0, 0, 0, light));

    OK(j.vibrate(70, 40, 900));
    j.update();
    OK(j.vibrate(70, 40, 0));
    batch(j);
    OK(matches(0, 0, 0, light));
    OK(j.vibrate(1, 2, 100));
    j.update();
    OK(j.vibrate(0, 0, 800));
    j.update();
    OK(matches(0, 0, 0, light));

    // Losing a single allocation for the stop must not leave a motor running.
    OK(j.vibrate(91, 22, 1000));
    j.update();
    OK(matches(0, 91, 22, light));
    failNextAllocation = true;
    OK(j.stopVibration());
    j.update();
    OK(!failNextAllocation);
    nowMs += 100;
    batch(j);
    OK(matches(0, 0, 0, light));

#if ES_JOY_RGB
    // Both orders in a single frame, including an explicit black LED.
    const Color black{};
    OK(j.setRGB(0, 0, 0) && j.vibrate(71, 55, 300));
    batch(j);
    OK(matches(0, 71, 55, &black));
    OK(j.vibrate(71, 0, 100) && j.setRGB(manual.r, manual.g, manual.b));
    j.update();
    OK(matches(0, 71, 0, light));
#endif

#if ES_JOY_PLAYERS > 1
    auto& other = pads[1];
    other.autoRGB(false);
    OK(identify(1));
    OK(j.vibrate(33, 0, 110) && other.vibrate(0, 77, 250));
    pollPlayers();
    OK(matches(0, 33, 0, light) && matches(1, 0, 77, nullptr));
    nowMs += 110;
    pollPlayers();
    OK(matches(0, 0, 0, light) && matches(1, 0, 77, nullptr));
    OK(other.stopVibration());
    batch(other);
    OK(matches(1, 0, 0, nullptr));
#endif

    // Hold a Bluetooth callback across a disconnect and reuse the same channel.
    sendButton(0, false);
    j.update();
    const unsigned oldCount = tx[0];
    deferCallbacks = true;
    OK(j.vibrate(100, 210, 500));
    j.update();
    OK(pendingCount && tx[0] == oldCount);
    cb->disconnected(dataId(0), 1);
    OK(!j.vibrate(80, 90));
    batch(j);
    OK(!j.connected() && !j.stopVibration());
    OK(identify(0));
    flushCallbacks();
    OK(tx[0] == oldCount);
    nowMs += 150;
    j.update();
#if ES_JOY_RGB
    OK(tx[0] == oldCount + 1 && matches(0, 0, 0, &player));
#else
    OK(tx[0] == oldCount);
#endif
#else
    OK(!j.vibrate(255, 255, 200) && !j.stopVibration());
#if ES_JOY_RGB
    const Color red{255, 0, 0};
    OK(j.setRGB(255, 0, 0));
    batch(j);
    OK(matches(0, 0, 0, &red));
#else
    OK(!tx[0]);
#endif
#endif
#endif
    return 0;
}
} // namespace

int main() {
    const int error = runTest();
    printf("Outputs J=%u PS4=%d RGB=%d vibration=%d total=%u error=%d\n", N, ES_JOY_PS4,
           ES_JOY_RGB, ES_JOY_VIBRATION, total, error);
    return error != 0;
}
