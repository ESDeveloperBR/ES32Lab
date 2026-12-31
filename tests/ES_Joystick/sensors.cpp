#define TEST_PS4_OUTPUTS 1
#define TEST_PS4_TONE 1
#define TEST_PS4_SENSORS 1
#include "SimulatedTransport.h"
#include "controllers/PS4/Tone.cpp"

int main() {
    using namespace bench;
    auto& pad = pads[0];
    miniIndex = N;
    addresses[0][5] = 1;
    assert(pad.begin());
    pollPlayers();
    assert(!pad.requestExtendedReport() && !pad.startMicrophoneTest());
    assert(openChannel(0, false) && openChannel(0, true));
    pad.update();
    sendButton(0, false);
    pad.update();
    assert(pad.connected() && !pad.motion().available() && pad.requestExtendedReport());
    assert(!pad.startMicrophoneTest());

    uint8_t hid[143] = {0xA1, 0x11, 0x80, 0, 128, 128, 128, 128, 8};
    auto* r = hid + 1;
    auto send = [&](size_t length, unsigned ms) {
        nowMs += ms;
        injectPacket(0, r, length);
        pad.update();
    };
    r[32] = 0x60;
    send(78, 1);
    assert(!pad.microphone().plugged && pad.motion().available());
    send(78, 48);
    assert(pad.microphone().plugged && !pad.microphone().active);
    assert(pad.startMicrophoneTest() && !pad.startMicrophoneTest());
    failNextAllocation = true;
    pad.update();
    pad.update();
    assert(lastReport[0][3] == 0xA1 && lastReport[0][24] == 64 && !lastReport[0][25]);
    assert(!pad.tone(800, 100));
    r[0] = 0x12;
    r[2] = 128;
    r[7] = 0x28;
    r[22] = 32;
    r[35] = 1;
    r[37] = 7;
    r[41] = 0x80;
    r[80] = 1;
    r[81] = 0xAD;
    r[84] = 0xD5;
    r[85] = 0x90;
    esjoy::ps4::finishReport(hid, sizeof(hid));
    send(142, 25);
    nowMs += 130;
    pad.update();
    assert(pad.microphone().frames == 1 && pad.microphone().level == 60);
    assert(pad.button1() && pad.motion().accel[0] == 8192 && pad.touch().count() == 1);
    r[7] = 8; // Invalid CRC must not change the input state.
    send(142, 10);
    assert(pad.microphone().invalid == 1 && pad.button1());
    r[0] = 0x11;
    r[2] = 0;
    r[32] = 0;
    send(78, 1);
    send(78, 41);
    pad.update();
    assert(!pad.microphone().active && !lastReport[0][3] && !lastReport[0][24]);
    r[32] = 0x60;
    send(78, 1);
    send(78, 41);
    assert(pad.startMicrophoneTest() && !pad.microphone().frames);
    for (int k = 0; k < 15; ++k) send(78, 1000);
    assert(!pad.microphone().active && !lastReport[0][3]);
    assert(pad.startMicrophoneTest() && pad.stopMicrophoneTest());
    pad.update();
    assert(!lastReport[0][3] && !lastReport[0][24]);
    assert(pad.startMicrophoneTest());
    pad.update();
    cb->disconnected(dataId(0), 1);
    pad.update();
    assert(!pad.motion().available() && !pad.microphone().plugged && !pad.microphone().active);
    puts("Combined PS4 input, motion and microphone sessions total=1");
    return 0;
}
