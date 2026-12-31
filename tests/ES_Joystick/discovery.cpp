#include "SimulatedTransport.h"

namespace {
using namespace bench;
using J = ES_Joystick;
using Mode = J::DiscoveryMode;
J& j = pads[0];
unsigned total;
#define OK(x)                                                                                        \
    do {                                                                                             \
        ++total;                                                                                     \
        if (!(x)) return __LINE__;                                                                   \
    } while (0)

void finishScan() {
#if ES_JOY_TCQI
    if (bleScanning) endBleScan();
#endif
    if (classicScanning) endClassicScan();
}

unsigned scans() {
    unsigned n = classicScans;
#if ES_JOY_TCQI
    n += bleScans;
#endif
    return n;
}

// Allow the radio to report an asynchronous stop, then outwait any retry timer.
bool staysPaused() {
    const unsigned before = scans();
    j.update();
    finishScan();
    for (unsigned tick = 0; tick < 150; ++tick) {
        nowMs += 100;
        j.update();
        if (scans() != before || J::discoveryActive() || !J::discoveryPaused()) return false;
    }
    return true;
}

bool waitForScan(const bool& active) {
    for (unsigned tick = 0; tick < 250 && !active; ++tick) {
        finishScan();
        nowMs += 100;
        j.update();
    }
    return active && J::discoveryActive();
}

// Early completion stresses the cooldown. Both transports must get fresh turns.
bool economyCadence() {
    unsigned classic = 0, ble = 0, lastClassic = 0, lastBle = 0;
    for (unsigned tick = 0; tick < 600; ++tick) {
        nowMs += 100;
        j.update();
        if (classicScanning) {
            if (!J::discoveryActive() || classicDuration != 1) return false;
            if (classic && nowMs - lastClassic < 5000) return false;
            lastClassic = nowMs;
            ++classic;
        }
#if ES_JOY_TCQI
        if (bleScanning) {
            if (!J::discoveryActive() || bleDuration != 1) return false;
            if (ble && nowMs - lastBle < 5000) return false;
            lastBle = nowMs;
            ++ble;
        }
#endif
        finishScan();
    }
    return (ES_JOY_PS4 || ES_JOY_MINI ? classic >= 2 : classic == 0) &&
           (ES_JOY_TCQI ? ble >= 2 : ble == 0);
}

int runTest() {
    miniIndex = N;
    addresses[0][5] = 1;
    J observer;
    OK(!J::discoveryPaused() && !J::discoveryActive() && J::discoveryMode() == Mode::NORMAL);
    J::setDiscoveryMode(Mode::ECONOMY);
    J::pauseDiscovery();
    OK(observer.discoveryPaused() && observer.discoveryMode() == Mode::ECONOMY);
    OK(j.begin());
    OK(staysPaused() && !scans() && j.discoveryMode() == Mode::ECONOMY);
    observer.resumeDiscovery();
    OK(!j.discoveryPaused() && economyCadence());
    J::pauseDiscovery();
    OK(staysPaused());
    J::setDiscoveryMode(Mode::NORMAL);
    OK(J::discoveryPaused() && J::discoveryMode() == Mode::NORMAL);

#if ES_JOY_TCQI
    J::resumeDiscovery();
    OK(waitForScan(bleScanning) && bleDuration == 2);
    J::pauseDiscovery();
    OK(staysPaused());

    // An unsuccessful stop must leave us waiting for the normal completion.
    J::resumeDiscovery();
    OK(waitForScan(bleScanning));
    failBleStop = true;
    J::pauseDiscovery();
    J::resumeDiscovery();
    failBleStop = false;
    OK(J::discoveryActive());
    advertise("TCQI");
    endBleScan();
    j.update();
    OK(!bleAttempts && !j.connected());

    // A completion already in flight can arrive before the stop acknowledgement.
    OK(waitForScan(bleScanning));
    deferBleStop = true;
    J::pauseDiscovery();
    J::pauseDiscovery();
    J::resumeDiscovery();
    advertise("TCQI");
    endBleScan();
    j.update();
    deferBleStop = false;
    esp_ble_gap_cb_param_t stopped{};
    gapBLE(ESP_GAP_BLE_SCAN_STOP_COMPLETE_EVT, &stopped);
    j.update();
    OK(!bleAttempts && !j.connected());
    J::pauseDiscovery();
    OK(staysPaused());

    // A target queued by GAP before pause must never start a delayed HID open.
    J::resumeDiscovery();
    OK(waitForScan(bleScanning));
    advertise("TCQI");
    endBleScan();
    J::pauseDiscovery();
    OK(staysPaused() && !bleAttempts && !j.connected());
    J::resumeDiscovery();
    OK(waitForScan(bleScanning) && !bleAttempts);
    advertise("TCQI");
    endBleScan();
    j.update();
    j.update();
    OK(bleAttempts == 1 && j.connected() && j.model() == J::Model::TCQI);
    J::pauseDiscovery();
    sendBleKey(0x28);
    j.update();
    OK(j.connected() && j.justPressed(J::BUTTON1));
    sendBleKey(0);
    j.update();
    OK(j.justReleased(J::BUTTON1));
    closeBle();
    OK(staysPaused() && !j.connected());
#endif

#if ES_JOY_PS4
    J::resumeDiscovery();
    OK(waitForScan(classicScanning) && classicDuration == 4);
    J::pauseDiscovery();
    OK(staysPaused());
    // A paused and immediately resumed scan must not resurrect a scheduled open.
    J::resumeDiscovery();
    OK(waitForScan(classicScanning));
    char name[] = "Wireless Controller";
    esp_bt_gap_cb_param_t::Prop property{ESP_BT_GAP_DEV_PROP_BDNAME, sizeof(name), name};
    esp_bt_gap_cb_param_t seen{};
    seen.disc_res.bda[5] = 19;
    seen.disc_res.prop = &property;
    seen.disc_res.num_prop = 1;
    gapClassic(ESP_BT_GAP_DISC_RES_EVT, &seen);
    deferCallbacks = true;
    j.update();
    OK(pendingCount == 1);
    J::pauseDiscovery();
    J::resumeDiscovery();
    const auto generation = esjoy::detail::slots[0].generation.load();
    flushCallbacks();
    OK(esjoy::detail::outgoing == esjoy::detail::Request::NONE &&
       esjoy::detail::slots[0].generation == generation);
    J::pauseDiscovery();
    OK(staysPaused());

    // The bonded controller can still initiate a connection without an inquiry.
    OK(openChannel(0, false) && openChannel(0, true));
    j.update();
    sendButton(0, false);
    j.update();
    OK(j.connected() && j.model() == J::Model::PS4 && j.deviceId());
    J::resumeDiscovery();
    j.update();
    J::pauseDiscovery();
    sendButton(0, true);
    j.update();
    OK(j.connected() && j.justPressed(J::BUTTON1) && !J::discoveryActive());
    sendButton(0, false);
    j.update();
    OK(j.justReleased(J::BUTTON1));
    cb->disconnected(dataId(0), 1);
    OK(staysPaused() && !j.connected());
#endif
    return 0;
}
} // namespace

int main() {
    const int error = runTest();
    printf("Discovery Classic=%d BLE=%d total=%u error=%d\n", ES_JOY_PS4 || ES_JOY_MINI,
           ES_JOY_TCQI, total, error);
    return error != 0;
}
