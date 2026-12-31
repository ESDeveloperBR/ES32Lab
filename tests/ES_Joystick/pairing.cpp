// The host test controls NVS, GAP completions and the clock. No radio or
// computer pairing records are used. Each scenario starts a fresh process.
#include "stub/TestBench.h"

namespace fixture {
struct Blob {
    uint8_t bytes[24 * 7]{};
    size_t size = 0;
};
Blob classic, ble, blocks, calibration, pending;
Blob* changed = nullptr;
bool failCommit = false;
unsigned writes = 0, commits = 0;

Blob* lookup(int handle, const char* key) {
    if (handle == 2 && strlen(key) == 12) return &calibration;
    if (handle != 1) return nullptr;
    if (!strcmp(key, "perfis_v1")) return &classic;
    if (!strcmp(key, "ble_v1")) return &ble;
    if (!strcmp(key, "blocks_v1")) return &blocks;
    return nullptr;
}
} // namespace fixture

static int nvs_open(const char* ns, int, nvs_handle_t* h) {
    if (!strcmp(ns, "esjoy11")) *h = 1;
    else if (!strcmp(ns, "esjoycal")) *h = 2;
    else return ESP_ERR_NVS_NOT_FOUND;
    return ESP_OK;
}
static int nvs_get_blob(int h, const char* key, void* data, size_t* n) {
    auto* blob = fixture::lookup(h, key);
    if (!blob || !blob->size) return ESP_ERR_NVS_NOT_FOUND;
    if (*n < blob->size) return -1;
    *n = blob->size;
    memcpy(data, blob->bytes, *n);
    return ESP_OK;
}
static int nvs_set_blob(int h, const char* key, const void* data, size_t n) {
    using namespace fixture;
    ++writes;
    changed = lookup(h, key);
    if (!changed || n > sizeof(pending.bytes)) return -1;
    memcpy(pending.bytes, data, n);
    pending.size = n;
    return ESP_OK;
}
static int nvs_erase_key(int h, const char* key) {
    ++fixture::writes;
    fixture::changed = fixture::lookup(h, key);
    fixture::pending.size = 0;
    return fixture::changed ? ESP_OK : ESP_ERR_NVS_NOT_FOUND;
}
static int nvs_commit(int) {
    using namespace fixture;
    ++commits;
    if (!failCommit && changed) *changed = pending;
    changed = nullptr;
    return failCommit ? -1 : ESP_OK;
}

#include "SimulatedTransport.h"

namespace {
using namespace bench;
using J = ES_Joystick;
using Status = J::PairingStatus;
using Model = J::Model;
J& first = pads[0];
J& second = pads[1];
J::Pairing info{};
unsigned total;
#define CHECK(expr) do { ++total; if (!(expr)) return __LINE__; } while (0)

bool start() {
    static_assert(N == 2, "The pairing tests use two player slots");
    miniIndex = 1;
    addresses[0][5] = 1;
    addresses[1][5] = 2;
    bleBonds.add(42);
    bleBonds.add(88); // The second BLE device was never used as a joystick.
    if (!first.begin() || !second.begin()) return false;
    pollPlayers();
    return true;
}

bool connectClassic(unsigned i) {
    if (!openChannel(i, false) || !openChannel(i, true)) return false;
    pollPlayers();
    sendButton(i, true);
    pollPlayers();
    return pads[i].connected() && pads[i].button1();
}

void event(bool isBle, const uint8_t* address, bool success) {
    if (isBle) {
        esp_ble_gap_cb_param_t e{};
        memcpy(e.remove_bond_dev_cmpl.bd_addr, address, 6);
        e.remove_bond_dev_cmpl.status = success ? ESP_BT_STATUS_SUCCESS : ESP_BT_STATUS_FAIL;
        gapBLE(ESP_GAP_BLE_REMOVE_BOND_DEV_COMPLETE_EVT, &e);
    } else {
        esp_bt_gap_cb_param_t e{};
        memcpy(e.remove_bond_dev_cmpl.bda, address, 6);
        e.remove_bond_dev_cmpl.status = success ? ESP_BT_STATUS_SUCCESS : ESP_BT_STATUS_FAIL;
        gapClassic(ESP_BT_GAP_REMOVE_BOND_DEV_COMPLETE_EVT, &e);
    }
}

void complete(bool success) {
    assert(classicBonds.waiting != bleBonds.waiting);
    auto& table = classicBonds.waiting ? classicBonds : bleBonds;
    table.complete(success);
    event(&table == &bleBonds, table.pending, success);
}

void tick() {
    nowMs += 20;
    pollPlayers();
}
bool submitted() {
    for (int i = 0; i < 160 && J::pairingStatus() == Status::BUSY; ++i) {
        if (classicBonds.waiting || bleBonds.waiting) return true;
        tick();
    }
    return false;
}
bool finish(Status expected = Status::DONE) {
    for (int i = 0; i < 350 && J::pairingStatus() == Status::BUSY; ++i) tick();
    tick();
    return J::pairingStatus() == expected;
}

bool scanTCQI(uint8_t address = 42) {
    for (unsigned i = 0; i < 200 && !bleScanning; ++i) {
        if (classicScanning) endClassicScan();
        nowMs += 100;
        pollPlayers();
    }
    if (!bleScanning) return false;
    advertise("TCQI", address);
    endBleScan();
    pollPlayers();
    pollPlayers();
    if (bleConnected) {
        sendBleKey(0x28);
        pollPlayers();
    }
    return true;
}

int blockClassic() {
    CHECK(!first.pairingId() && !first.forget() && !first.block());
    CHECK(start() && J::pairingCapacity() == 24);
    CHECK(!J::pairing(0, info) && !J::pairing(25, info) && !J::pairing(255, info));
    CHECK(!J::block(0) && !J::forget(25) && !J::unblock(255));
    CHECK(connectClassic(0) && connectClassic(1));
    CHECK(first.pairingId() == 1 && first.deviceId() == 1);
    CHECK(second.pairingId() == 2 && second.deviceId() == 2);
    CHECK(J::pairing(1, info) && info.id == 1 && info.model == Model::PS4);
    CHECK(info.registered && info.player == 1 && !info.blocked);
    CHECK(first.block() && finish());
    CHECK(!first.connected() && !first.pairingId() && second.connected());
    CHECK(!classicBonds.requests && classicBonds.contains(1));
    CHECK(J::pairing(1, info) && !info.player && info.registered && info.blocked);
    CHECK(!openChannel(0, false));
    CHECK(fixture::blocks.size == 24 * 7);
    CHECK(first.unblock() && finish());
    CHECK(J::pairing(1, info) && !info.blocked && info.registered);
    CHECK(connectClassic(0) && first.pairingId() == 1);
    first.disconnect();
    pollPlayers();
    CHECK(!first.connected() && J::pairing(1, info) && info.registered);
    CHECK(J::block(1) && finish() && !openChannel(0, false));
    CHECK(J::unblock(1) && finish() && connectClassic(0));
    CHECK(second.connected() && second.pairingId() == 2);
    return 0;
}

int forgetClassic() {
    CHECK(start() && connectClassic(0) && connectClassic(1));
    CHECK(first.setDeadZone(28) && first.saveCalibration());
    CHECK(first.forget() && submitted());
    CHECK(classicBonds.waiting && classicBonds.pending[5] == 1);
    CHECK(!first.connected() && second.connected() && J::pairingStatus() == Status::BUSY);
    CHECK(!J::forget(2) && !J::forgetAll() && !J::block(2));
    event(true, addresses[0], true);
    event(false, addresses[1], true);
    tick();
    CHECK(J::pairingStatus() == Status::BUSY && !openChannel(0, false));
    complete(true);
    CHECK(finish() && !classicBonds.contains(1) && !J::pairing(1, info));
    CHECK(!openChannel(0, false));
    CHECK(J::pairing(2, info) && info.model == Model::MINI && info.player == 2);
    CHECK(second.connected() && second.pairingId() == 2);
    CHECK(classicBonds.contains(2) && classicBonds.requests == 1 && !bleBonds.requests);
    CHECK(fixture::calibration.size == 22);
    CHECK(fixture::classic.bytes[6] == 0 && fixture::classic.bytes[13] == 1);
    return 0;
}

int bleAndAll() {
    CHECK(start() && scanTCQI() && bleConnected);
    const auto id = first.pairingId();
    CHECK(id >= 13 && id <= 24 && first.deviceId() == 0);
    CHECK(J::pairing(id, info) && info.model == Model::TCQI && info.player == 1);
    CHECK(first.block() && finish() && !bleConnected);
    CHECK(scanTCQI() && !bleConnected && bleAttempts == 1);
    CHECK(J::unblock(id) && finish());
    CHECK(scanTCQI() && bleConnected && first.pairingId() == id);
    CHECK(connectClassic(1));
    CHECK(first.forget() && submitted() && bleBonds.waiting && !bleConnected);
    CHECK(bleBonds.pending[5] == 42 && second.connected());
    complete(true);
    CHECK(finish() && !bleBonds.contains(42) && !J::pairing(id, info));
    CHECK(bleBonds.contains(88) && !classicBonds.requests);
    bleBonds.add(42);
    CHECK(scanTCQI() && bleConnected);
    CHECK(J::block(id) && finish());
    CHECK(J::forgetAll() && submitted());
    complete(true);
    CHECK(submitted());
    complete(true);
    CHECK(finish());
    CHECK(!first.connected() && !second.connected() && !J::pairing(1, info));
    CHECK(!classicBonds.contains(2) && classicBonds.contains(1) && classicBonds.contains(5));
    CHECK(bleBonds.contains(88) && !bleBonds.contains(42));
    CHECK(classicBonds.requests == 1 && bleBonds.requests == 2);
    CHECK(J::pairing(id, info) && info.blocked && !info.registered);
    CHECK(scanTCQI() && !bleConnected);
    CHECK(J::unblock(id) && finish() && !J::pairing(id, info));
    return 0;
}

int failures() {
    CHECK(start() && connectClassic(0));
    fixture::failCommit = true;
    CHECK(!first.block() || finish(Status::ERROR));
    CHECK(J::pairing(1, info) && info.registered && !info.blocked);
    fixture::failCommit = false;
    classicBonds.reject = true;
    CHECK(J::forget(1) && finish(Status::ERROR));
    CHECK(J::pairing(1, info) && info.registered && classicBonds.contains(1));
    classicBonds.reject = false;
    CHECK(J::forget(1) && submitted());
    complete(false);
    CHECK(finish(Status::ERROR) && J::pairing(1, info) && info.registered);
    CHECK(J::forget(1) && submitted());
    CHECK(finish(Status::ERROR) && J::pairing(1, info));
    complete(false);
    tick();
    CHECK(J::pairingStatus() == Status::ERROR && classicBonds.contains(1));
    CHECK(J::forget(1) && submitted());
    complete(true);
    CHECK(finish() && !J::pairing(1, info));
    return 0;
}

int reuse() {
    CHECK(start() && connectClassic(0));
    CHECK(first.block() && finish());
    CHECK(J::forget(1) && submitted());
    complete(true);
    CHECK(finish() && J::pairing(1, info) && !info.registered && info.blocked);
    // A new PS4 can use the player slot, but a reserved block keeps its own ID.
    addresses[0][5] = 3;
    CHECK(connectClassic(0) && first.pairingId() == 2);
    CHECK(J::unblock(1) && finish() && !J::pairing(1, info));
    first.disconnect();
    pollPlayers();
    addresses[0][5] = 4;
    CHECK(connectClassic(0) && first.pairingId() == 1);
    CHECK(J::block(1) && finish());
    // The object's last block was for another address. Never act on a reused ID.
    CHECK(!first.unblock());
    CHECK(J::pairing(1, info) && info.blocked && !openChannel(0, false));
    CHECK(J::unblock(1) && finish() && connectClassic(0));
    CHECK(J::forget(2) && submitted() && classicBonds.pending[5] == 3);
    complete(true);
    CHECK(finish() && first.connected() && first.pairingId() == 1);
    CHECK(classicBonds.contains(4) && !classicBonds.contains(3));
    return 0;
}

// Same six address bytes on two different transports. A BLE controller can
// complete HID setup without leaving a bond on the ESP32.
int unbondedBle() {
    CHECK(start() && connectClassic(0));
    CHECK(scanTCQI(1) && bleConnected && !bleBonds.contains(1));
    CHECK(first.pairingId() == 1 && second.pairingId() == 13);
    CHECK(second.block() && finish());
    CHECK(first.connected() && !second.connected());
    CHECK(second.unblock() && finish() && scanTCQI(1) && second.connected());
    bleBonds.failRead = true;
    CHECK(second.forget() && finish(Status::ERROR));
    CHECK(J::pairing(13, info) && info.registered && !info.player);
    bleBonds.failRead = false;
    CHECK(J::forget(13) && finish());
    CHECK(!J::pairing(13, info) && first.connected() && first.pairingId() == 1);
    CHECK(!classicBonds.requests && !bleBonds.requests && classicBonds.contains(1));
    return 0;
}

int inconsistent() {
    // The active registration and the saved block must describe the same controller.
    fixture::classic.size = 12 * 7;
    fixture::classic.bytes[5] = 1;
    fixture::classic.bytes[6] = uint8_t(Model::PS4);
    fixture::blocks.size = 24 * 7;
    fixture::blocks.bytes[5] = 2;
    fixture::blocks.bytes[6] = uint8_t(Model::PS4);
    CHECK(!first.begin() && first.phase() == J::Phase::ERROR);
    CHECK(!J::forgetAll() && !J::unblock(1));
    CHECK(!classicBonds.requests && !bleBonds.requests);
    return 0;
}

int startupReadError() {
    fixture::classic.size = 12 * 7;
    fixture::classic.bytes[5] = 1;
    fixture::classic.bytes[6] = uint8_t(Model::PS4);
    classicBonds.failRead = true;
    CHECK(!first.begin() && first.phase() == J::Phase::ERROR);
    CHECK(classicBonds.reads && !cb && !classicBonds.requests);
    CHECK(!first.update() && !J::forgetAll() && !J::pairing(1, info));
    CHECK(!fixture::writes && !fixture::commits && fixture::classic.bytes[5] == 1);
    return 0;
}

int startupEmpty() {
    // The SDK can reject a zero-length list, even when the count is valid.
    classicBonds.count = 0;
    classicBonds.failRead = true;
    CHECK(first.begin() && first.update());
    CHECK(!classicBonds.reads && !classicBonds.requests);
    CHECK(!J::pairing(1, info) && !J::forgetAll());
    CHECK(!fixture::writes && !fixture::commits);
    return 0;
}

int retryClose() {
    CHECK(start() && scanTCQI() && first.connected() && first.button1());
    const auto packets = first.packets();
    refuseBleCloses = 1;
    CHECK(first.forget());
    tick();
    CHECK(bleCloseAttempts == 1 && bleConnected && !bleBonds.requests);
    sendBleKey(0);
    pollPlayers();
    CHECK(bleCloseAttempts == 1 && first.packets() == packets);
    nowMs += 199;
    pollPlayers();
    CHECK(bleCloseAttempts == 1 && bleConnected && !bleBonds.requests);
    ++nowMs;
    pollPlayers();
    CHECK(bleCloseAttempts == 2 && !bleConnected);
    CHECK(submitted() && bleBonds.waiting && bleBonds.requests == 1);
    complete(true);
    CHECK(finish() && !first.connected() && !first.pairingId());
    CHECK(!J::pairing(13, info) && !bleBonds.contains(42) && bleCloseAttempts == 2);
    return 0;
}

// Reproduce a cold boot with blocked Classic and BLE records.
int restore() {
    using namespace fixture;
    classic.size = fixture::ble.size = 12 * 7;
    blocks.size = 24 * 7;
    classic.bytes[5] = 1;
    classic.bytes[6] = uint8_t(Model::PS4);
    fixture::ble.bytes[5] = 42;
    fixture::ble.bytes[6] = uint8_t(Model::TCQI);
    memcpy(blocks.bytes, classic.bytes, 7);
    memcpy(blocks.bytes + 12 * 7, fixture::ble.bytes, 7);
    CHECK(start());
    CHECK(J::pairing(1, info) && info.blocked && info.registered);
    CHECK(J::pairing(13, info) && info.blocked && info.registered);
    CHECK(!openChannel(0, false) && scanTCQI() && !bleConnected);
    CHECK(J::unblock(1) && finish() && connectClassic(0));
    CHECK(J::unblock(13) && finish() && scanTCQI() && bleConnected);
    CHECK(second.pairingId() == 13 && first.pairingId() == 1);
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    const char* mode = argc == 2 ? argv[1] : "";
    const int error = !strcmp(mode, "block") ? blockClassic()
                      : !strcmp(mode, "forget") ? forgetClassic()
                      : !strcmp(mode, "ble") ? bleAndAll()
                      : !strcmp(mode, "fail") ? failures()
                      : !strcmp(mode, "reuse") ? reuse()
                      : !strcmp(mode, "unbonded") ? unbondedBle()
                      : !strcmp(mode, "inconsistent") ? inconsistent()
                      : !strcmp(mode, "boot-error") ? startupReadError()
                      : !strcmp(mode, "boot-empty") ? startupEmpty()
                      : !strcmp(mode, "retry-close") ? retryClose()
                      : !strcmp(mode, "restore") ? restore() : -1;
    printf("Pairing %s total=%u error=%d\n", mode, total, error);
    return error != 0;
}
