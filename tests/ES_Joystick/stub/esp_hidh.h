#pragma once
#include "esp_gap_ble_api.h"
using esp_event_base_t = const char*;
enum { ESP_HIDH_OPEN_EVENT, ESP_HIDH_CLOSE_EVENT, ESP_HIDH_INPUT_EVENT, ESP_HID_TRANSPORT_BLE };
struct esp_hidh_dev_t {
    esp_bd_addr_t address;
};
struct esp_hidh_event_data_t {
    struct {
        esp_hidh_dev_t* dev;
        int status;
    } open;
    struct {
        esp_hidh_dev_t* dev;
        int reason;
    } close;
    struct {
        esp_hidh_dev_t* dev;
        uint8_t* data;
        size_t length;
        unsigned report_id, map_index;
    } input;
};
struct esp_hidh_config_t {
    void (*callback)(void*, esp_event_base_t, int32_t, void*);
    int stackSize;
    void* arg;
};
struct esp_hid_report_item_t {
    unsigned map_index, report_id, report_type, protocol_mode, value_len;
};
namespace bench {
static esp_hidh_config_t hostBLE;
static esp_hidh_dev_t devBLE;
static bool failBleOpen, bleConnected;
static unsigned bleAttempts;
static unsigned bleCloseAttempts, refuseBleCloses;
inline void sendBleKey(uint8_t key, uint8_t id = 2, uint8_t secondKey = 0) {
    assert(bleConnected);
    esp_hidh_event_data_t e{};
    uint8_t bytes[8] = {0, 0, key, secondKey};
    e.input = {&devBLE, bytes, sizeof(bytes), id, 0};
    hostBLE.callback(hostBLE.arg, nullptr, ESP_HIDH_INPUT_EVENT, &e);
}
inline void closeBle() {
    assert(bleConnected);
    bleConnected = false;
    esp_hidh_event_data_t e{};
    e.close.dev = &devBLE;
    hostBLE.callback(hostBLE.arg, nullptr, ESP_HIDH_CLOSE_EVENT, &e);
}
} // namespace bench
inline int esp_hidh_init(const esp_hidh_config_t* cfg) {
    bench::hostBLE = *cfg;
    return ESP_OK;
}
inline void esp_hidh_gattc_event_handler() {}
inline int esp_ble_gattc_register_callback(void (*)()) {
    return ESP_OK;
}
inline uint8_t* esp_hidh_dev_bda_get(esp_hidh_dev_t* dev) {
    return dev->address;
}
inline int esp_hidh_dev_transport_get(esp_hidh_dev_t*) {
    return ESP_HID_TRANSPORT_BLE;
}
inline unsigned esp_hidh_dev_vendor_id_get(esp_hidh_dev_t*) {
    return 0x0F0F;
}
inline unsigned esp_hidh_dev_product_id_get(esp_hidh_dev_t*) {
    return 0;
}
inline unsigned esp_hidh_dev_usage_get(esp_hidh_dev_t*) {
    return 1;
}
inline int esp_hidh_dev_reports_get(esp_hidh_dev_t*, size_t*, esp_hid_report_item_t**) {
    return ESP_OK;
}
inline esp_hidh_dev_t* esp_hidh_dev_open(uint8_t* address, int transport, esp_ble_addr_type_t) {
    using namespace bench;
    assert(!bleConnected && transport == ESP_HID_TRANSPORT_BLE);
    ++bleAttempts;
    if (failBleOpen) return nullptr;
    memcpy(devBLE.address, address, 6);
    esp_ble_gap_cb_param_t req{};
    memcpy(req.ble_security.ble_req.bd_addr, address, 6);
    req.ble_security.ble_req.bd_addr[5] ^= 1;
    bleAccepted = true;
    gapBLE(ESP_GAP_BLE_SEC_REQ_EVT, &req);
    assert(!bleAccepted);
    req.ble_security.ble_req.bd_addr[5] ^= 1;
    gapBLE(ESP_GAP_BLE_SEC_REQ_EVT, &req);
    assert(bleAccepted);
    bleConnected = true;
    esp_hidh_event_data_t e{};
    e.open.dev = &devBLE;
    hostBLE.callback(hostBLE.arg, nullptr, ESP_HIDH_OPEN_EVENT, &e);
    return &devBLE;
}
inline int esp_ble_gap_disconnect(uint8_t* address) {
    assert(!memcmp(address, bench::devBLE.address, 6));
    ++bench::bleCloseAttempts;
    if (bench::refuseBleCloses) {
        --bench::refuseBleCloses;
        return -1;
    }
    bench::closeBle();
    return ESP_OK;
}
inline int esp_hidh_dev_close(esp_hidh_dev_t* dev) {
    return esp_ble_gap_disconnect(dev->address);
}
