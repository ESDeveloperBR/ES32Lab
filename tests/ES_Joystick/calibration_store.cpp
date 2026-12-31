// Use synthetic Classic addresses and a private in-memory NVS namespace.
#include "stub/TestBench.h"
namespace fixture {
uint8_t saved[22]{}, staged[22]{};
char key[13]{}, pending[13]{};
bool present = false, deleting = false, fail = false, truncated = false;
unsigned writes = 0;
}
static int nvs_open(const char* ns, int mode, nvs_handle_t* h) {
    if (strcmp(ns, "esjoycal")) return ESP_ERR_NVS_NOT_FOUND;
    *h = mode == NVS_READONLY ? 1 : 2;
    return ESP_OK;
}
static int nvs_get_blob(nvs_handle_t h, const char* k, void* data, size_t* size) {
    using namespace fixture;
    if (h != 1 || !present || strcmp(k, key) || *size != sizeof(saved))
        return ESP_ERR_NVS_NOT_FOUND;
    if (truncated) --*size;
    memcpy(data, saved, *size);
    return ESP_OK;
}
static int nvs_set_blob(nvs_handle_t h, const char* k, const void* data, size_t size) {
    using namespace fixture;
    if (h != 2 || size != sizeof(saved) || strlen(k) != 12) return -1;
    memcpy(staged, data, size);
    strcpy(pending, k);
    deleting = false;
    ++writes;
    return ESP_OK;
}
static int nvs_erase_key(nvs_handle_t h, const char* k) {
    using namespace fixture;
    if (h != 2 || !present || strcmp(k, key)) return ESP_ERR_NVS_NOT_FOUND;
    deleting = true;
    ++writes;
    return ESP_OK;
}
static int nvs_commit(nvs_handle_t h) {
    using namespace fixture;
    if (h != 2 || fail) return -1;
    present = !deleting;
    if (present) {
        memcpy(saved, staged, sizeof(saved));
        strcpy(key, pending);
    }
    return ESP_OK;
}
#include "SimulatedTransport.h"

int main() {
    using namespace bench;
    using namespace fixture;
    using J = ES_Joystick;
    using F = J::Feature;
    using C = J::Capability;
    unsigned count = 0;
#define CHECK(x) do { ++count; if (!(x)) { printf("Error at line %d\n", __LINE__); return 1; } } while (0)
    J& pad = pads[0];
    miniIndex = N;
    auto connect = [&](unsigned id) {
        addresses[0][5] = id;
        assert(openChannel(0, false) && openChannel(0, true));
        pad.update();
        sendButton(0, true, true);
        pad.update();
    };
    auto leave = [&]() {
        cb->disconnected(dataId(0), 1);
        pad.update();
    };
    CHECK(pad.begin() && pad.update());
    CHECK(!pad.saveCalibration() && !pad.eraseCalibration() && !pad.setDeadZone(3));
    CHECK(pad.capability(F::LEFT_STICK) == C::UNKNOWN);
    connect(2);
    CHECK(pad.connected() && pad.rawAxes().count == 4 && !pad.calibrationLoaded());
    CHECK(pad.capability(F::SPEAKER) == C::UNKNOWN && pad.capability(F::RGB) == C::UNKNOWN);
    CHECK(pad.capability(F::RIGHT_STICK) == C::CONFIRMED);
    CHECK(pad.capability(F::ANALOG_L2) == C::UNKNOWN);
    uint8_t trigger[] = {1, 128, 128, 128, 128, 8, 0, 0, 255, 0};
    injectPacket(0, trigger, 10); pad.update();
    CHECK(pad.capability(F::ANALOG_L2) == C::UNKNOWN);
    auto pressure = [&](uint8_t l, uint8_t r) {
        trigger[8] = l;
        trigger[9] = r;
        injectPacket(0, trigger, 10);
        pad.update();
    };
    // Release-only levels and separate presses must not confirm a trigger.
    pressure(253, 255);
    pressure(224, 217);
    pressure(61, 0);
    pressure(0, 54);
    CHECK(pad.capability(F::ANALOG_L2) == C::UNKNOWN);
    CHECK(pad.capability(F::ANALOG_R2) == C::UNKNOWN);
    pressure(73, 3);
    pressure(80, 252);
    pressure(88, 50);
    CHECK(pad.capability(F::ANALOG_L2) == C::UNKNOWN);
    pressure(89, 127);
    CHECK(pad.capability(F::ANALOG_L2) == C::CONFIRMED);
    CHECK(pad.capability(F::ANALOG_R2) == C::UNKNOWN);
    pressure(255, 0);
    pressure(0, 30);
    pressure(0, 78);
    CHECK(pad.capability(F::ANALOG_R2) == C::CONFIRMED);
    CHECK(pad.setCapability(F::ANALOG_R2, C::UNKNOWN));
    pressure(0, 100);
    pressure(0, 170);
    CHECK(pad.capability(F::ANALOG_R2) == C::UNKNOWN);
    CHECK(pad.setCapability(F::SPEAKER, C::UNAVAILABLE));
    CHECK(pad.capability(F::SPEAKER) == C::UNAVAILABLE);
    CHECK(!pad.setCapability(F::LEFT_STICK, C::UNKNOWN));
    CHECK(!pad.setDeadZone(250) && pad.setDeadZone(32));
    J::Calibration c = pad.calibration();
    CHECK(c.swapButtons(1, 4) && pad.setCalibration(c));
    CHECK(!writes && !pad.calibrationLoaded());
    fail = true;
    CHECK(!pad.saveCalibration() && !present);
    fail = false;
    CHECK(pad.saveCalibration() && present && pad.calibrationLoaded());
    CHECK(!strcmp(key, "000000000002"));
    pad.resetCalibration();
    CHECK(!pad.calibrationLoaded() && pad.calibration().x.deadZone == 8 && present);
    leave();
    connect(3);
    CHECK(!pad.calibrationLoaded() && pad.button1() && !pad.button4());
    CHECK(pad.capability(F::SPEAKER) == C::UNKNOWN && pad.capability(F::ANALOG_L2) == C::UNKNOWN);
    CHECK(pad.eraseCalibration() && present);
    leave();
    connect(2);
    CHECK(pad.calibrationLoaded() && pad.button4() && pad.justPressed(J::BUTTON4));
    CHECK(pad.calibration().rx.deadZone == 32 && pad.calibration().y.deadZone == 32);
    CHECK(writes == 2);
    leave();
    // Invalid records must not affect the current controller or be rewritten.
    truncated = true;
    connect(2);
    CHECK(pad.button1() && !pad.calibrationLoaded());
    leave();
    truncated = false;
    const unsigned offsets[] = {0, 1, 2, 18};
    for (unsigned offset : offsets) {
        const auto old = saved[offset];
        saved[offset] = 255;
        connect(2);
        CHECK(!pad.calibrationLoaded() && pad.button1() && writes == 2);
        leave();
        saved[offset] = old;
    }
    connect(2);
    fail = true;
    CHECK(!pad.eraseCalibration() && pad.calibrationLoaded() && pad.button4());
    fail = false;
    CHECK(pad.eraseCalibration() && !present && !pad.calibrationLoaded());
    CHECK(pad.button1() && !pad.justPressed(J::BUTTON1) && !pad.justReleased(J::BUTTON4));
    leave();
    connect(2);
    CHECK(!pad.calibrationLoaded() && pad.button1());
    leave();
#if ES_JOY_TCQI
    for (unsigned i = 0; !bleScanning && i < 150; ++i) {
        if (classicScanning) endClassicScan();
        nowMs += 100;
        pad.update();
    }
    CHECK(bleScanning);
    advertise("TCQI"); endBleScan(); pad.update(); pad.update();
    CHECK(pad.connected() && pad.model() == J::Model::TCQI && !pad.rawAxes().count);
    CHECK(!pad.setCalibration(c) && !pad.setDeadZone(12));
    CHECK(!pad.saveCalibration() && !pad.eraseCalibration());
    CHECK(pad.capability(F::LEFT_STICK) == C::UNAVAILABLE);
    CHECK(pad.capability(F::SPEAKER) == C::UNAVAILABLE);
#endif
    printf("Calibration storage and capabilities total=%u\n", count);
}
