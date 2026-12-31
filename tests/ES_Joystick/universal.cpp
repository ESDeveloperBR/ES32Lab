#include "SimulatedTransport.h"

// Exercise the actual ES_Joystick code with simulated queues, clock and radio.
// All reports arrive through ESP-IDF callbacks.
namespace {
using namespace bench;
using esjoy::Model;
using J = ES_Joystick;
using D = J::Direction;
using B = J::Button;
const D directions[] = {J::UP, J::DOWN, J::LEFT, J::RIGHT};
const B buttons[] = {J::BUTTON1, J::BUTTON2, J::BUTTON3, J::BUTTON4, J::START};
const uint8_t code[] = {0x4F, 0x50, 0x52, 0x51, 0x28};
const uint8_t position[] = {0, 4, 6, 2, 8};
const uint16_t key[] = {0xB5, 0xB6, 0xB3, 0xB4, 0xEA, 0x28, 0xE9, 0x224, 0xCD};
J& j = pads[0];
enum Profile { TCQI, PS4, GAME, KEY };

// Send equivalent input in each measured report format.
void sendInput(Profile model, unsigned i, bool active) {
    if (model == TCQI) {
        sendBleKey(active ? code[i] : 0);
    } else if (model == PS4) {
        const uint8_t mask[] = {0, 0, 0, 0, 0x20, 0x40, 0x10, 0x80, 0};
        uint8_t p[] = {1, 128, 128, 128, 128, 8, 0, 0, 0, 0};
        if (active) {
            p[5] = i < 4 ? position[i] : uint8_t(8 | mask[i]);
            if (i == 8) p[6] = 0x20;
        }
        injectPacket(0, p, sizeof(p));
    } else if (model == GAME) {
        uint8_t p[] = {4, 127, 127, 127, 128, 0x0F, 0, 0, 0};
        if (active) {
            if (i < 4)
                p[5] = position[i];
            else if (i == 8)
                p[6] = 8;
            else
                p[5] |= uint8_t(1 << i);
        }
        injectPacket(0, p, sizeof(p));
    } else if (i == 5) {
        injectPacket(0, active ? ProfileTests::enter : ProfileTests::releaseA, 9);
    } else {
        const uint16_t cod = active ? key[i] : 0;
        const uint8_t p[] = {3, uint8_t(cod), uint8_t(cod >> 8), 0, 0};
        injectPacket(0, p, sizeof(p));
    }
}

// Independent masks check all nine public actions for each report,
// including the absent actions and both edges.
bool matchesInput(unsigned state, unsigned risingMask = 0, unsigned fallingMask = 0) {
    const bool current[] = {j.up(),      j.down(),    j.left(),    j.right(), j.button1(),
                            j.button2(), j.button3(), j.button4(), j.start()};
    if (j.input().directions != (state & 15) || j.input().buttons != (state >> 4)) return false;
    for (unsigned i = 0; i < 9; ++i) {
        const bool rose = i < 4 ? j.justPressed(directions[i]) : j.justPressed(buttons[i - 4]);
        const bool fell = i < 4 ? j.justReleased(directions[i]) : j.justReleased(buttons[i - 4]);
        if (current[i] != bool(state & (1u << i)) || rose != bool(risingMask & (1u << i)) ||
            fell != bool(fallingMask & (1u << i)))
            return false;
    }
    return true;
}

bool waitForBle() {
    for (unsigned i = 0; i < 160 && !bleScanning; ++i) {
        if (classicScanning) endClassicScan();
        nowMs += 100;
        pollPlayers();
    }
    return bleScanning;
}

unsigned total = 0, actions = 0;
#define OK(x)                                                                                        \
    do {                                                                                             \
        ++total;                                                                                     \
        if (!(x)) return __LINE__;                                                                   \
    } while (0)
int testCommands(Profile profile) {
    const unsigned before = actions;
    for (unsigned i = 0; i < (profile == TCQI ? 5u : 9u); ++i) {
        const unsigned bit = 1u << i;
        // All four samples arrive during one clock tick. Each update() must
        // expose one sample, including very short pulses.
        sendInput(profile, i, true);
        sendInput(profile, i, true);
        sendInput(profile, i, false);
        sendInput(profile, i, false);
        for (unsigned k = 0; k < 4; ++k) {
            const bool changed = j.update();
            if (j.justPressed(J::BUTTON1)) ++actions;
            OK(changed == !(k % 2));
            OK(matchesInput(k < 2 ? bit : 0, k == 0 ? bit : 0, k == 2 ? bit : 0));
            OK(j.connected());
        }
        OK(!j.update() && matchesInput(0));
    }
    OK(actions == before + 1 && !j.dropped());
    return 0;
}
int testTCQI() {
    using namespace ProfileTests;
    Profiles f;
    uint8_t p[10] = {2, 0, 0, 0x28};
    OK(rejects(f, Model::AUTO, p, 9) && isNeutral(f.current));
    OK(rejects(f, Model::MINI, p, 9) && rejects(f, Model::PS4, p, 9));
    const Model m = Model::TCQI;
    OK(f.receive(m, p, 9, 0) && f.current.buttons == 1);
    for (unsigned n = 0; n <= 10; ++n)
        if (n != 9) OK(rejects(f, m, p, n));
    for (unsigned i = 0; i < 3; ++i) {
        p[i] ^= 1;
        OK(rejects(f, m, p, 9));
        p[i] ^= 1;
    }
    for (unsigned i = 0; i < 256; ++i) {
        uint8_t expected = 0;
        for (unsigned k = 0; k < 5; ++k)
            if (code[k] == i) expected = uint8_t(1 << k);
        p[3] = uint8_t(i);
        if (!expected && i) {
            OK(rejects(f, m, p, 9));
            continue;
        }
        OK(f.receive(m, p, 9, 0));
        OK(f.current.directions == (expected & 15) && f.current.buttons == (expected >> 4));
        OK(f.current.x == ((expected & 4) ? -512 : (expected & 8) ? 511 : 0));
        OK(f.current.y == ((expected & 1) ? -512 : (expected & 2) ? 511 : 0));
        OK(f.current.model == m && f.current.confirmed && f.current.mode == Mode::UNKNOWN);
    }
    p[3] = 0x4F;
    p[4] = 0x28;
    OK(f.receive(m, p, 9, 0) && f.current.directions == up && f.current.buttons == 1);
    OK(rejects(f, Model::PS4, ps4X, 10) && rejects(f, Model::MINI, gameX, 9));
    f.reset();
    OK(isNeutral(f.current));
    return 0;
}
int runTest() {
    static_assert(N == 1, "Controller switching requires exactly one player slot.");
    if (int error = testTCQI()) return error;
    OK(!j.connected() && matchesInput(0));
    OK(j.begin());
    pollPlayers();
    OK(initCount == 1 && j.player() == 1 && cb && gapBLE);
    // A partial name or prefix must never enable a device.
    OK(waitForBle());
    advertise("TCQ");
    advertise("TCQI2", 41, false);
    endBleScan();
    pollPlayers();
    OK(!bleAttempts && !j.connected());
    OK(waitForBle());
    advertise("TCQI");
    advertise("TCQI", 43);
    endBleScan();
    pollPlayers();
    OK(!bleAttempts && !j.connected());
    // The slot must be reusable after a failed BLE open.
    failBleOpen = true;
    OK(waitForBle());
    advertise("TCQI");
    endBleScan();
    pollPlayers();
    pollPlayers();
    OK(bleAttempts == 1 && !j.connected() && matchesInput(0));
    failBleOpen = false;
    OK(waitForBle());
    advertise("TCQI");
    advertise("TCQI");
    endBleScan();
    pollPlayers();
    pollPlayers();
    OK(bleAttempts == 2 && j.connected() && j.model() == Model::TCQI);
    OK(!j.deviceId() && !j.packets() && matchesInput(0));
    OK(!j.setRGB(1, 2, 3));
    addresses[0][5] = 2;
    miniIndex = 1;
    OK(!openChannel(0, false) && j.connected());
    if (int error = testCommands(TCQI)) return error;
    // Button and neutral reports are already queued at the first update.
    sendBleKey(0x28);
    sendBleKey(0);
    OK(j.update() && matchesInput(16, 16));
    OK(j.update() && matchesInput(0, 0, 16));
    sendBleKey(0x4F, 2, 0x28);
    OK(j.update() && matchesInput(17, 17));
    sendBleKey(0x28, 1);
    OK(!j.update() && matchesInput(17));
    sendBleKey(0);
    closeBle();
    pollPlayers();
    OK(!j.connected() && !j.packets() && matchesInput(0));
    // A PS4 takes the slot while BLE is scanning. A previously received
    // TCQI advertisement cannot displace it.
    OK(waitForBle());
    advertise("TCQI");
    OK(openChannel(0, false) && openChannel(0, true));
    endBleScan();
    pollPlayers();
    sendButton(0, false);
    pollPlayers();
    OK(bleAttempts == 2 && j.connected() && j.model() == Model::PS4 && matchesInput(0));
    const auto ps4DeviceId = j.deviceId();
    OK(ps4DeviceId > 0 && j.player() == 1);
    if (int error = testCommands(PS4)) return error;
    // Repeated reports with X held must not trigger another press.
    sendButton(0, true);
    pollPlayers();
    OK(matchesInput(16, 16));
    for (unsigned i = 0; i < 600; ++i) {
        nowMs += 5;
        sendButton(0, true, true);
        pollPlayers();
        OK(matchesInput(16) && j.connected() && !bleScanning && !classicScanning);
    }
    cb->disconnected(dataId(0), 1);
    pollPlayers();
    OK(!j.connected() && matchesInput(0));
    addresses[0][5] = 1;
    miniIndex = 0;
    OK(openChannel(0, false) && openChannel(0, true));
    pollPlayers();
    sendButton(0, false);
    pollPlayers();
    OK(j.connected() && j.model() == Model::MINI && matchesInput(0) && j.player() == 1);
    OK(j.deviceId() && j.deviceId() != ps4DeviceId);
    if (int error = testCommands(GAME)) return error;
    OK(j.mode() == J::Mode::GAME);
    if (int error = testCommands(KEY)) return error;
    OK(j.mode() == J::Mode::KEY);
    OK(actions == 4);
    j.disconnect();
    pollPlayers();
    OK(!j.connected() && matchesInput(0));
    OK(waitForBle());
    advertise("TCQI", 42, false);
    endBleScan();
    pollPlayers();
    pollPlayers();
    OK(j.connected() && j.model() == Model::TCQI && !j.deviceId() && !j.packets());
    if (int error = testCommands(TCQI)) return error;
    j.disconnect();
    pollPlayers();
    pollPlayers();
    OK(actions == 5 && !j.connected() && !bleConnected && matchesInput(0));
    OK(initCount == 1 && j.player() == 1);
    return 0;
}
} // namespace
int main() {
    const int error = runTest();
    printf("CP15 TCQI/PS4/GAME/KEY/TCQI actions=%u total=%u error=%d\n", actions, total, error);
    return error != 0;
}
