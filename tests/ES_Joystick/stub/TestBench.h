#pragma once
// Deterministic host-side substitutes for the ESP32 APIs used by the library.
// These stubs never access physical hardware or saved devices.
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifndef ESP_IDF_VERSION_MAJOR
#define ESP_IDF_VERSION_MAJOR 4
#define ESP_IDF_VERSION_MINOR 4
#endif
#define CONFIG_IDF_TARGET_ESP32 1
#define CONFIG_BTDM_CTRL_BR_EDR_MAX_ACL_CONN_EFF 2
#define BTDM_CONTROLLER_BR_EDR_MAX_ACL_CONN_LIMIT 7
#define CONFIG_BT_ACL_CONNECTIONS 7
#define BT_CONTROLLER_INIT_CONFIG_DEFAULT() {3, 2}

struct Print {
    void (*onPrint)(const char*) = nullptr;
    void printf(const char* format, ...) {
        if (onPrint) onPrint(format);
    }
    void println(const char*) {}
};
namespace bench {
static unsigned nowMs, acl, initCount;
static unsigned queuesCreated, queuesDeleted, failQueueAt;
}
class ES_TimeInterval {
    unsigned start = 0;

public:
    void resetMillis() { start = bench::nowMs; }
    unsigned stopwatchStopMillis() const { return bench::nowMs - start; }
    bool intervalMillis(unsigned dt) {
        if (stopwatchStopMillis() < dt) return false;
        resetMillis();
        return true;
    }
};
using portMUX_TYPE = int;
constexpr int portMUX_INITIALIZER_UNLOCKED = 0, pdTRUE = 1;
inline void portENTER_CRITICAL(int*) {}
inline void portEXIT_CRITICAL(int*) {}
struct Queue {
    unsigned capacity, bytes, first, used;
    uint8_t data[64][128];
};
namespace bench {
static Queue queues[6]; // Four Classic sessions plus BLE events and reports.
}
using QueueHandle_t = Queue*;
inline unsigned uxQueueMessagesWaiting(Queue* f) { return f->used; }
inline QueueHandle_t xQueueCreate(unsigned size, unsigned bytes) {
    assert(size && size <= 64 && bytes && bytes <= 128);
    if (bench::failQueueAt && !--bench::failQueueAt) return nullptr;
    for (auto& f : bench::queues) {
        if (f.capacity) continue;
        ++bench::queuesCreated;
        f.capacity = size;
        f.bytes = bytes;
        f.first = f.used = 0;
        return &f;
    }
    return nullptr;
}
inline void vQueueDelete(QueueHandle_t f) {
    assert(f && f->capacity);
    f->capacity = 0;
    ++bench::queuesDeleted;
}
inline void xQueueReset(Queue* f) {
    f->first = f->used = 0;
}
inline bool xQueueSend(Queue* f, const void* p, unsigned) {
    if (f->used == f->capacity) return false;
    memcpy(f->data[(f->first + f->used) % f->capacity], p, f->bytes);
    ++f->used;
    return true;
}
inline bool xQueueReceive(Queue* f, void* p, unsigned) {
    if (!f->used) return false;
    memcpy(p, f->data[f->first], f->bytes);
    f->first = (f->first + 1) % f->capacity;
    --f->used;
    return true;
}
enum {
    ESP_OK = 0,
    ESP_BT_CONTROLLER_STATUS_IDLE = 0,
    ESP_BT_CONTROLLER_STATUS_INITED,
    ESP_BT_GAP_DISC_STATE_CHANGED_EVT,
    ESP_BT_GAP_DISCOVERY_STARTED,
    ESP_BT_GAP_DISC_RES_EVT,
    ESP_BT_GAP_DEV_PROP_COD,
    ESP_BT_GAP_DEV_PROP_BDNAME,
    ESP_BT_GAP_DEV_PROP_EIR,
    ESP_BT_EIR_TYPE_CMPL_LOCAL_NAME,
    ESP_BT_EIR_TYPE_SHORT_LOCAL_NAME,
    ESP_BT_GAP_AUTH_CMPL_EVT,
    ESP_BT_GAP_CFM_REQ_EVT,
    ESP_BT_GAP_PIN_REQ_EVT,
    ESP_BT_GAP_REMOVE_BOND_DEV_COMPLETE_EVT,
    ESP_BT_INQ_MODE_GENERAL_INQUIRY,
    ESP_BT_IO_CAP_NONE,
    ESP_BT_SP_IOCAP_MODE,
    ESP_BT_CONNECTABLE,
    ESP_BT_NON_DISCOVERABLE,
    NVS_READONLY,
    NVS_READWRITE
};
using esp_bd_addr_t = uint8_t[6];
using esp_err_t = int;
using esp_bt_status_t = int;
constexpr int ESP_BT_STATUS_SUCCESS = 0, ESP_BT_STATUS_FAIL = 1;
constexpr int ESP_ERR_NVS_NOT_FOUND = -10;
using esp_bt_pin_code_t = uint8_t[16];
using esp_bt_gap_cb_event_t = int;
using esp_bt_mode_t = int;
using esp_bt_io_cap_t = int;
using nvs_handle_t = int;
struct esp_bt_controller_config_t {
    int mode, bt_max_acl_conn;
};
struct esp_bt_gap_cb_param_t {
    struct Prop {
        int type, len;
        void* val;
    };
    struct {
        int state;
    } disc_st_chg;
    struct {
        esp_bd_addr_t bda;
        Prop* prop;
        int num_prop;
    } disc_res;
    struct {
        esp_bd_addr_t bda;
        int stat;
    } auth_cmpl;
    struct {
        esp_bd_addr_t bda;
    } cfm_req;
    struct {
        esp_bd_addr_t bda;
        bool min_16_digit;
    } pin_req;
    struct {
        esp_bd_addr_t bda;
        esp_bt_status_t status;
    } remove_bond_dev_cmpl;
};
inline int esp_bt_controller_get_status() {
    return bench::initCount ? ESP_BT_CONTROLLER_STATUS_INITED : ESP_BT_CONTROLLER_STATUS_IDLE;
}
inline bool btStart() {
    return bench::initCount == 1;
}
inline int esp_bt_controller_init(esp_bt_controller_config_t* c) {
    ++bench::initCount;
    bench::acl = c->bt_max_acl_conn;
    return ESP_OK;
}
namespace bench {
// Removing a bond is asynchronous. Only a successful completion removes the
// address from this table, which is separate from the library's own registry.
struct BondTable {
    esp_bd_addr_t entries[16]{};
    int count = 0;
    esp_bd_addr_t pending{};
    bool waiting = false, reject = false, failRead = false;
    unsigned requests = 0, reads = 0;
    explicit BondTable(unsigned n = 0) {
        for (unsigned i = 1; i <= n; ++i) add(i);
    }
    void add(uint8_t id) {
        assert(count < 16);
        memset(entries[count], 0, 6);
        entries[count++][5] = id;
    }
    int index(const uint8_t* address) const {
        for (int i = 0; i < count; ++i)
            if (!memcmp(address, entries[i], 6)) return i;
        return -1;
    }
    bool contains(uint8_t id) const {
        esp_bd_addr_t address{};
        address[5] = id;
        return index(address) >= 0;
    }
    int request(uint8_t* address) {
        ++requests;
        if (waiting || reject || index(address) < 0) return -1;
        memcpy(pending, address, 6);
        waiting = true;
        return ESP_OK;
    }
    void complete(bool success) {
        const int i = index(pending);
        assert(waiting && i >= 0);
        waiting = false;
        if (success) {
            --count;
            if (i != count) memcpy(entries[i], entries[count], 6);
        }
    }
};
static BondTable classicBonds(5);
} // namespace bench
inline int esp_bt_gap_get_bond_device_num() { return bench::classicBonds.count; }
inline int esp_bt_gap_get_bond_device_list(int* n, esp_bd_addr_t* bonded) {
    auto& table = bench::classicBonds;
    ++table.reads;
    if (table.failRead) return -1;
    if (*n > table.count) *n = table.count;
    if (*n) memcpy(bonded, table.entries, *n * sizeof(esp_bd_addr_t));
    return ESP_OK;
}
inline int esp_bt_gap_remove_bond_device(esp_bd_addr_t address) {
    return bench::classicBonds.request(address);
}
inline const char* esp_err_to_name(int) {
    return "simulated";
}
inline uint8_t* esp_bt_gap_resolve_eir_data(...) {
    return nullptr;
}
inline int nvs_open(...) {
    return ESP_ERR_NVS_NOT_FOUND;
}
inline int nvs_get_blob(...) {
    return ESP_ERR_NVS_NOT_FOUND;
}
inline int nvs_close(...) {
    return 0;
}
inline int nvs_set_blob(...) {
    return 0;
}
inline int nvs_erase_key(...) {
    return ESP_ERR_NVS_NOT_FOUND;
}
inline int nvs_commit(...) {
    return 0;
}
inline int esp_bt_controller_enable(...) {
    return ESP_OK;
}
inline int esp_bluedroid_init() {
    return ESP_OK;
}
inline int esp_bluedroid_enable() {
    return ESP_OK;
}
inline int esp_bt_dev_set_device_name(...) {
    return ESP_OK;
}
namespace bench {
static void (*gapClassic)(esp_bt_gap_cb_event_t, esp_bt_gap_cb_param_t*);
static bool classicScanning, bleScanning;
static unsigned classicScans, classicDuration;
inline void endClassicScan() {
    if (!classicScanning) return;
    classicScanning = false;
    esp_bt_gap_cb_param_t e{};
    gapClassic(ESP_BT_GAP_DISC_STATE_CHANGED_EVT, &e);
}
} // namespace bench
inline int esp_bt_gap_register_callback(decltype(bench::gapClassic) cb) {
    bench::gapClassic = cb;
    return ESP_OK;
}
inline int esp_bt_gap_start_discovery(int, unsigned duration, int) {
    bench::classicDuration = duration;
    using namespace bench;
    assert(!classicScanning && !bleScanning);
    classicScanning = true;
    ++classicScans;
    esp_bt_gap_cb_param_t e{};
    e.disc_st_chg.state = ESP_BT_GAP_DISCOVERY_STARTED;
    gapClassic(ESP_BT_GAP_DISC_STATE_CHANGED_EVT, &e);
    return ESP_OK;
}
inline int esp_bt_gap_cancel_discovery() {
    bench::endClassicScan();
    return ESP_OK;
}
inline int esp_bt_gap_set_security_param(...) {
    return ESP_OK;
}
inline int esp_bt_gap_set_scan_mode(...) {
    return ESP_OK;
}
inline int esp_bt_gap_ssp_confirm_reply(...) {
    return ESP_OK;
}
inline int esp_bt_gap_pin_reply(...) {
    return ESP_OK;
}
