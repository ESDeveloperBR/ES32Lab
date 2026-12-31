#pragma once
#include "TestBench.h"
// Simulate the ESP32 APIs below the production callbacks and queues.
// The test controls time, scan completion, advertisements and input.
using esp_ble_addr_type_t = int;
using esp_gap_ble_cb_event_t = int;
enum {
    ESP_GAP_BLE_SCAN_PARAM_SET_COMPLETE_EVT = 1,
    ESP_GAP_BLE_SCAN_START_COMPLETE_EVT,
    ESP_GAP_BLE_SCAN_RESULT_EVT,
    ESP_GAP_BLE_SCAN_STOP_COMPLETE_EVT,
    ESP_GAP_SEARCH_INQ_CMPL_EVT,
    ESP_GAP_SEARCH_INQ_RES_EVT,
    ESP_BLE_EVT_NON_CONN_ADV,
    ESP_BLE_EVT_DISC_ADV,
    ESP_GAP_BLE_SEC_REQ_EVT,
    ESP_GAP_BLE_AUTH_CMPL_EVT,
    ESP_BLE_AD_TYPE_NAME_CMPL = 9,
    BLE_ADDR_TYPE_PUBLIC,
    BLE_SCAN_TYPE_ACTIVE,
    BLE_SCAN_FILTER_ALLOW_ALL,
    BLE_SCAN_DUPLICATE_DISABLE,
    ESP_IO_CAP_NONE,
    ESP_LE_AUTH_BOND,
    ESP_BLE_SM_IOCAP_MODE,
    ESP_BLE_SM_AUTHEN_REQ_MODE,
    ESP_GAP_BLE_REMOVE_BOND_DEV_COMPLETE_EVT
};
struct esp_ble_bond_dev_t {
    esp_bd_addr_t bd_addr;
};
struct esp_ble_gap_cb_param_t {
    struct {
        int status;
    } scan_param_cmpl, scan_start_cmpl, scan_stop_cmpl;
    struct {
        int search_evt, ble_evt_type, rssi;
        esp_ble_addr_type_t ble_addr_type;
        uint8_t adv_data_len, scan_rsp_len, ble_adv[62];
        esp_bd_addr_t bda;
    } scan_rst;
    struct {
        struct {
            esp_bd_addr_t bd_addr;
        } ble_req;
        struct {
            esp_bd_addr_t bd_addr;
            bool success;
            unsigned fail_reason;
        } auth_cmpl;
    } ble_security;
    struct {
        esp_bt_status_t status;
        esp_bd_addr_t bd_addr;
    } remove_bond_dev_cmpl;
};
struct esp_ble_scan_params_t {
    int a, b, c, d, e, f;
};
namespace bench {
static BondTable bleBonds;
static void (*gapBLE)(esp_gap_ble_cb_event_t, esp_ble_gap_cb_param_t*);
static unsigned bleScans, bleDuration;
static bool failBleStop, deferBleStop;
static bool bleAccepted;
inline void advertise(const char* name, uint8_t id = 42, bool scanResponse = true) {
    assert(bleScanning);
    esp_ble_gap_cb_param_t e{};
    auto& a = e.scan_rst;
    a.search_evt = ESP_GAP_SEARCH_INQ_RES_EVT;
    a.bda[5] = id;
    a.rssi = -45;
    const size_t n = strlen(name);
    assert(n <= 29);
    if (scanResponse) {
        a.adv_data_len = 3;
        a.ble_adv[0] = 2;
        a.ble_adv[1] = 1;
        a.ble_adv[2] = 6;
        a.scan_rsp_len = uint8_t(n + 2);
    } else
        a.adv_data_len = uint8_t(n + 2);
    auto* field = a.ble_adv + (scanResponse ? a.adv_data_len : 0);
    field[0] = uint8_t(n + 1);
    field[1] = ESP_BLE_AD_TYPE_NAME_CMPL;
    memcpy(field + 2, name, n);
    gapBLE(ESP_GAP_BLE_SCAN_RESULT_EVT, &e);
}
inline void endBleScan() {
    assert(bleScanning);
    bleScanning = false;
    esp_ble_gap_cb_param_t e{};
    e.scan_rst.search_evt = ESP_GAP_SEARCH_INQ_CMPL_EVT;
    gapBLE(ESP_GAP_BLE_SCAN_RESULT_EVT, &e);
}
} // namespace bench
inline int esp_ble_get_bond_device_num() { return bench::bleBonds.count; }
inline int esp_ble_get_bond_device_list(int* n, esp_ble_bond_dev_t* bonded) {
    auto& table = bench::bleBonds;
    ++table.reads;
    if (table.failRead) return -1;
    if (*n > table.count) *n = table.count;
    for (int i = 0; i < *n; ++i) memcpy(bonded[i].bd_addr, table.entries[i], 6);
    return ESP_OK;
}
inline int esp_ble_remove_bond_device(esp_bd_addr_t address) {
    return bench::bleBonds.request(address);
}
inline int esp_ble_gap_register_callback(decltype(bench::gapBLE) cb) {
    bench::gapBLE = cb;
    return ESP_OK;
}
inline int esp_ble_gap_set_security_param(...) {
    return ESP_OK;
}
inline int esp_ble_gap_security_rsp(uint8_t*, bool accept) {
    bench::bleAccepted = accept;
    return ESP_OK;
}
inline int esp_ble_gap_set_scan_params(esp_ble_scan_params_t* cfg) {
    assert(cfg->a == BLE_SCAN_TYPE_ACTIVE);
    esp_ble_gap_cb_param_t e{};
    bench::gapBLE(ESP_GAP_BLE_SCAN_PARAM_SET_COMPLETE_EVT, &e);
    return ESP_OK;
}
inline int esp_ble_gap_stop_scanning() {
    using namespace bench;
    if (failBleStop || !bleScanning) return 1;
    if (!deferBleStop) {
        bleScanning = false;
        esp_ble_gap_cb_param_t e{};
        gapBLE(ESP_GAP_BLE_SCAN_STOP_COMPLETE_EVT, &e);
    }
    return ESP_OK;
}
inline int esp_ble_gap_start_scanning(unsigned duration) {
    bench::bleDuration = duration;
    using namespace bench;
    assert(!classicScanning && !bleScanning);
    bleScanning = true;
    ++bleScans;
    esp_ble_gap_cb_param_t e{};
    gapBLE(ESP_GAP_BLE_SCAN_START_COMPLETE_EVT, &e);
    return ESP_OK;
}
inline int esp_ble_gap_disconnect(uint8_t* address);
