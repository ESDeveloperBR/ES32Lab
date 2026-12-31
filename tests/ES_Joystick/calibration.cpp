#include "SimulatedTransport.h"

namespace {
using namespace bench;
using J = ES_Joystick;
using Raw = J::RawAxes;
using Calibration = J::Calibration;
unsigned total = 0;
#define OK(x)                                                                                        \
    do {                                                                                             \
        ++total;                                                                                     \
        if (!(x)) return __LINE__;                                                                   \
    } while (0)

Raw axes(uint8_t x, uint8_t y, uint8_t rx = 128, uint8_t ry = 128, uint8_t count = 4) {
    Raw raw{};
    raw.x = x;
    raw.y = y;
    raw.rx = rx;
    raw.ry = ry;
    raw.hat = 8;
    raw.count = count;
    return raw;
}

int testAxes() {
    // The reference functions predate calibration and use independent arithmetic.
    Calibration cal;
    OK(cal.valid() && cal.x.minimum == 0 && cal.x.center == 128 && cal.x.maximum == 255 &&
       cal.x.deadZone == 8);
    for (unsigned i = 0; i < 256; ++i) {
        const auto raw = axes(i, 255 - i, i ^ 128, i ^ 127);
        J::InputState state;
        state.model = J::Model::PS4;
        cal.apply(state, raw);
        OK(cal.x.normalize(raw.x) == ProfileTests::normalized(raw.x));
        OK(state.x == ProfileTests::normalized(raw.x) && state.y == ProfileTests::normalized(raw.y));
        OK(state.rx == ProfileTests::normalized(raw.rx) && state.ry == ProfileTests::normalized(raw.ry));
        OK(state.directions == ProfileTests::expectedDirection(raw.x, raw.y));
    }

    auto& axis = cal.x;
    axis.minimum = 56;
    axis.center = 120;
    axis.maximum = 184;
    OK(axis.valid() && cal.valid());
    OK(axis.normalize(0) == -512 && axis.normalize(56) == -512);
    OK(axis.normalize(184) == 511 && axis.normalize(255) == 511);
    OK(axis.normalize(111) < 0 && axis.normalize(112) == 0);
    OK(axis.normalize(127) == 0 && axis.normalize(128) > 0);
    for (unsigned i = 1; i < 256; ++i)
        OK(axis.normalize(i - 1) <= axis.normalize(i));

    // 180 is below the legacy right threshold. The new maximum makes it a strong tilt.
    auto raw = axes(180, 128);
    J::InputState state;
    state.model = J::Model::PS4;
    cal.apply(state, raw);
    OK(state.x > 400 && state.directions == J::RIGHT);
    for (raw.hat = 0; raw.hat < 8; ++raw.hat) {
        cal.apply(state, raw);
        OK(state.directions == ProfileTests::hat[raw.hat] && state.x > 400);
    }

    J::AxisCalibration bad = axis;
    bad.minimum = bad.center;
    OK(!bad.valid());
    bad = axis;
    bad.maximum = bad.center;
    OK(!bad.valid());
    bad = axis;
    bad.minimum = 200;
    OK(!bad.valid());
    bad = axis;
    bad.deadZone = 65;
    OK(!bad.valid() && bad.normalize(0) == 0 && bad.normalize(255) == 0);
    cal.ry = bad;
    OK(!cal.valid());
    axis.deadZone = 0;
    OK(axis.normalize(119) < 0 && !axis.normalize(120) && axis.normalize(121) > 0);
    axis.minimum = 104;
    axis.maximum = 136;
    OK(axis.valid());
    ++axis.minimum;
    OK(!axis.valid());
    return 0;
}

int testButtons() {
    Calibration cal;
    OK(!cal.swapButtons(0, 1) && !cal.swapButtons(4, 5));
    OK(cal.face[0] == 1 && cal.face[1] == 2 && cal.face[2] == 3 && cal.face[3] == 4);
    OK(cal.swapButtons(1, 3) && cal.swapButtons(2, 4) && cal.valid());
    // Check every combination, preserving all non-face buttons and trigger levels.
    const uint16_t other = J::L1 | J::R2 | J::TOUCHPAD | J::START;
    for (unsigned mask = 0; mask < 16; ++mask) {
        J::InputState state;
        state.model = J::Model::PS4;
        state.buttons = other | mask;
        state.l2 = 72;
        state.r2 = 201;
        cal.apply(state, axes(128, 128));
        const unsigned swapped = ((mask & 3) << 2) | (mask >> 2);
        OK(state.buttons == (other | swapped) && state.l2 == 72 && state.r2 == 201);
    }
    J::InputState digital;
    digital.model = J::Model::TCQI;
    digital.x = -512;
    digital.directions = J::LEFT;
    digital.buttons = J::BUTTON1;
    cal.apply(digital, Raw{});
    OK(digital.x == -512 && digital.directions == J::LEFT && digital.buttons == J::BUTTON1);
    digital.model = J::Model::MINI;
    digital.mode = J::Mode::KEY;
    cal.apply(digital, Raw{});
    OK(digital.x == -512 && digital.directions == J::LEFT && digital.buttons == J::BUTTON3);
    cal.face[0] = cal.face[1];
    OK(!cal.valid());
    cal.face[0] = 0;
    OK(!cal.valid());
    cal.face[0] = 5;
    OK(!cal.valid());
    return 0;
}

int testSampler() {
    J::CalibrationSampler sampler;
    Calibration result;
    OK(!sampler.finish(result));
    OK(!sampler.addRange(axes(0, 255)));
    OK(!sampler.addCenter(Raw{}));
    sampler.reset();
    OK(!sampler.addCenter(axes(95, 128)));
    OK(!sampler.addCenter(axes(128, 128)));
    sampler.reset();
    OK(!sampler.addCenter(axes(128, 128, 128, 161)));
    sampler.reset();
    OK(sampler.addCenter(axes(96, 160)));
    OK(sampler.addCenter(axes(112, 144)));
    OK(!sampler.addCenter(axes(113, 144)));
    OK(!sampler.finish(result));

    sampler.reset();
    OK(sampler.addCenter(axes(114, 126, 138, 144)));
    OK(sampler.addCenter(axes(115, 126, 138, 144)));
    OK(!sampler.finish(result));
    // All four axes must travel at least 48 units on each side of the rounded center.
    OK(sampler.addRange(axes(68, 78, 90, 96)));
    OK(sampler.addRange(axes(163, 174, 186, 191)));
    OK(!sampler.finish(result));
    OK(sampler.addRange(axes(67, 126, 138, 144)));
    OK(!sampler.finish(result));
    OK(result.x.center == 128 && result.x.minimum == 0 && result.x.maximum == 255);
    OK(sampler.addRange(axes(115, 126, 138, 192)));
    OK(sampler.finish(result) && result.valid());
    OK(result.x.center == 115 && result.x.minimum == 67 && result.x.maximum == 163);
    OK(result.y.center == 126 && result.rx.center == 138 && result.ry.center == 144);
    OK(result.x.deadZone == 8 && result.ry.deadZone == 8);

    sampler.reset();
    OK(result.swapButtons(1, 4));
    OK(sampler.addCenter(axes(123, 134, 0, 255, 2)));
    OK(!sampler.addRange(axes(0, 255)));
    OK(sampler.addRange(axes(10, 240, 0, 255, 2)));
    OK(!sampler.addCenter(axes(123, 134, 0, 255, 2)));
    OK(sampler.addRange(axes(235, 7, 0, 255, 2)));
    OK(sampler.finish(result) && result.valid());
    OK(result.x.center == 123 && result.y.center == 134);
    OK(result.rx.center == 138 && result.ry.center == 144 && result.face[0] == 4);

    sampler.reset();
    OK(sampler.addCenter(axes(120, 128)) && sampler.addCenter(axes(136, 128)));
    OK(sampler.addRange(axes(0, 0, 0, 0)) && sampler.addRange(axes(255, 255, 255, 255)));
    OK(sampler.finish(result) && result.x.center == 128 && result.x.deadZone == 9);
    OK(!result.x.normalize(120) && !result.x.normalize(136) && result.x.normalize(137) > 0);
    return 0;
}

int testSessions() {
    miniIndex = N;
    const uint8_t ps[] = {1, 114, 140, 116, 143, 0x28, 0, 0, 78, 177};
    for (unsigned i = 0; i < N; ++i) {
        addresses[i][5] = uint8_t(i + 2);
        auto& pad = pads[i];
        OK(pad.begin() && pad.update());
        OK(openChannel(i, false) && openChannel(i, true) && pad.update());
        injectPacket(i, ps, sizeof(ps));
        OK(pad.update() && pad.model() == J::Model::PS4 && pad.button1());
        const auto raw = pad.rawAxes();
        OK(raw.count == 4 && raw.x == 114 && raw.y == 140 && raw.rx == 116 && raw.ry == 143 &&
           raw.hat == 8);
    }

    J& first = pads[0];
    Calibration cal;
    cal.x.center = 114;
    cal.y.center = 140;
    cal.rx.center = 116;
    cal.ry.center = 143;
    OK(cal.swapButtons(1, 3) && first.setCalibration(cal) && first.button3() &&
       !first.justPressed(J::BUTTON3) && !first.justReleased(J::BUTTON1));
    cal.face[0] = 0;
    OK(!first.setCalibration(cal) && first.calibration().face[0] == 3);
    injectPacket(0, ps, sizeof(ps));
    OK(!first.update() && !first.x() && !first.y() && !first.input().rx && !first.input().ry);
    OK(first.button3() && !first.button1() && first.rawAxes().x == 114);
#if ES_JOY_PLAYERS > 1
    injectPacket(1, ps, sizeof(ps));
    pads[1].update();
    OK(pads[1].button1() && !pads[1].button3() && pads[1].x() == ProfileTests::normalized(114));
    OK(pads[1].calibration().x.center == 128 && first.calibration().x.center == 114);
#endif

    // Replace the PS4 between polls. Its RAM remap must never reach the next device.
    cb->disconnected(dataId(0), 1);
    miniIndex = 0;
    addresses[0][5] = 1;
    OK(openChannel(0, false) && openChannel(0, true) && first.update());
    OK(!first.rawAxes().count && !first.button3() && !first.justReleased(J::BUTTON3));
    sendButton(0, true);
    OK(first.update() && first.model() == J::Model::MINI && first.mode() == J::Mode::GAME);
    OK(first.rawAxes().count == 2 && first.rawAxes().x == 127 && first.rawAxes().hat == 15);
    OK(first.button1() && !first.button3() && first.calibration().x.center == 128);
    sendButton(0, false);
    OK(first.update() && first.justReleased(J::BUTTON1));

    // In KEY, keyboard Enter and media X have independent releases. A replay
    // must merge physical state before remapping it, never remap a previous result.
    Calibration mini;
    OK(mini.swapButtons(1, 2) && first.setCalibration(mini));
    const uint8_t rightX[] = {3, 0xB4, 0, 0xEA, 0};
    injectPacket(0, ProfileTests::enter, 9);
    injectPacket(0, ProfileTests::enter, 9);
    injectPacket(0, rightX, sizeof(rightX));
    injectPacket(0, rightX, sizeof(rightX));
    injectPacket(0, ProfileTests::releaseA, 9);
    injectPacket(0, ProfileTests::releaseMedia, 5);
    OK(first.update() && first.mode() == J::Mode::KEY && !first.rawAxes().count);
    OK(first.justPressed(J::BUTTON1) && !first.button2());
    OK(!first.update() && first.button1() && !first.button2() && !first.justPressed(J::BUTTON1));
    OK(first.update() && first.button1() && first.justPressed(J::BUTTON2) && first.right());
    OK(!first.update() && first.button1() && first.button2() && first.x() == 511);
    OK(first.update() && first.justReleased(J::BUTTON1) && first.button2() && first.right());
    OK(first.update() && first.justReleased(J::BUTTON2) && !first.right() && !first.x());
    first.resetCalibration();
    injectPacket(0, ProfileTests::keyX, 5);
    OK(first.update() && first.justPressed(J::BUTTON1) && !first.button2());
    return 0;
}

int runTest() {
    if (int error = testAxes()) return error;
    if (int error = testButtons()) return error;
    if (int error = testSampler()) return error;
    return testSessions();
}
} // namespace

int main() {
    const int error = runTest();
    printf("Calibration J=%u total=%u error=%d\n", N, total, error);
    return error != 0;
}
