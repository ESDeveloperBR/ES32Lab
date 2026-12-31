#include "../core/Support.h"
#if ES32LAB_HAS_JOYSTICK

#include "Session.h"

// Recent Arduino-ESP32 releases reclaim unused controller memory before setup().
// Keep the reservations private to the radio implementation. Its controller
// starts in dual mode even when a single controller profile is selected.
#if ESP_IDF_VERSION_MAJOR == 5
#if __has_include(<esp32-hal-alloc-bt-classic-mem.h>)
#include <esp32-hal-alloc-bt-classic-mem.h>
#elif __has_include(<esp32-hal-bt-mem.h>)
#include <esp32-hal-bt-mem.h>
#endif
#if __has_include(<esp32-hal-alloc-ble-mem.h>)
#include <esp32-hal-alloc-ble-mem.h>
#endif
#endif

namespace esjoy {
namespace detail {

Session slots[kSlots];
std::atomic<Radio> radio{Radio::OFF};
std::atomic<uint32_t> revision{0};
ES_TimeInterval discoveryTimer;
bool scanning = false;

std::atomic<bool> discovering{false}, paused{false}, discardInquiry{false};
using DiscoveryMode = ES_Joystick::DiscoveryMode;
DiscoveryMode searchMode = DiscoveryMode::NORMAL;
std::atomic<uint32_t> rejections{0};
Print* trace = nullptr;

std::atomic<Request> outgoing{Request::NONE};
esp_bd_addr_t candidate;
Model candidateHint = Model::AUTO;
uint32_t candidateRevision = 0;

#if ES_JOY_TCQI
// Only the application task accesses these two objects. The atomic reservation
// prevents an incoming Classic connection from claiming the same slot.
BluetoothBLE ble;
Session* bleSlot = nullptr;
bool reserveBLE() {
    if (bleSlot || !canScan() || discovering || outgoing != Request::NONE) return false;
    auto* v = freeSlot();
    if (!v || !v->reserve()) return false;
    v->hint = Model::TCQI;
    ++revision;
    bleSlot = v;
    return true;
}
void updateBLE() {
    ble.update(!discovering && outgoing == Request::NONE && canScan(), reserveBLE,
               searchMode == DiscoveryMode::ECONOMY);
    if (bleSlot) {
        bleSlot->drops += ble.takeDrops();
        if (ble.connected()) {
            if (ble.closing()) return;
            if (bleSlot->status != Phase::CONNECTED) {
                bleSlot->selectDevice(ble.address(), Model::TCQI);
                rememberBLE(ble.address());
            }
            bleSlot->status = Phase::CONNECTED;
        } else if (!ble.openingHID()) {
            // The BLE queue is clear. Leave Classic L2CAP channels untouched.
            auto* v = bleSlot;
            recordPeak(v->peak, ble.takePeak());
            bleSlot = nullptr;
            v->hint = Model::AUTO;
            ++v->generation;
            ++revision;
            v->status = Phase::SEARCHING;
        }
    }
    if (ble.failed()) radio = Radio::ERROR;
}
#endif

// Share discovery between transports. With active players, favor incoming
// reconnections and spend less time scanning.
void updateDiscovery() {
    servicePairings();
#if ES_JOY_TCQI
    updateBLE();
    if (ble.scanning()) return;
    if (!ES_JOY_PS4 && !ES_JOY_MINI) return;
#endif
    if (discovering) {
        scanning = true;
        return;
    }
    if (scanning) {
        scanning = false;
        discoveryTimer.resetMillis();
    }
    Request p = Request::SEEN;
    if (outgoing.compare_exchange_strong(p, Request::SCHEDULED)) {
        if (!postToBluetooth(connectCandidate, nullptr)) outgoing = Request::SEEN;
        return;
    }
    if (p != Request::NONE || !canScan()) {
        discoveryTimer.resetMillis();
        return;
    }
    bool active = false;
    for (auto& v : slots)
        active |= v.status == Phase::CONNECTED;
    const bool economy = searchMode == DiscoveryMode::ECONOMY;
    const unsigned interval = active ? 10000 : economy ? 6500 : bondCount ? 1700 : 500;
    if (!discoveryTimer.intervalMillis(interval)) return;
    discardInquiry = false;
    discovering = true;
    if (trace) trace->printf("Busca BT ativo=%d\n", active);
    if (esp_bt_gap_start_discovery(ESP_BT_INQ_MODE_GENERAL_INQUIRY, economy ? 1 : 4, 0) != ESP_OK)
        discovering = false;
}

// Arduino-ESP32 2.0.17 defaults to two BR/EDR links. Select the capacity
// once before enabling the controller.
bool startRadio() {
    if (esp_bt_controller_get_status() != ESP_BT_CONTROLLER_STATUS_IDLE) {
        if (trace) trace->println("Inicie ES_Joystick antes de outro servico Bluetooth");
        return false;
    }
    esp_bt_controller_config_t cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    cfg.bt_max_acl_conn = kLinks;
    if (trace)
        trace->printf("Bluetooth ACL solicitado=%u padrao=%u host=%u vagas=%u\n", kLinks,
                      CONFIG_BTDM_CTRL_BR_EDR_MAX_ACL_CONN_EFF, CONFIG_BT_ACL_CONNECTIONS, kSlots);
    const auto err = esp_bt_controller_init(&cfg);
    if (err != ESP_OK) {
        if (trace) trace->printf("Falha ao iniciar radio %s\n", esp_err_to_name(err));
        return false;
    }
    // Link the HAL so initArduino() keeps the Bluetooth memory. In INITED state
    // btStart() only enables the controller already configured above.
    if (esp_bt_controller_get_status() != ESP_BT_CONTROLLER_STATUS_INITED || !btStart()) {
        if (trace) trace->println("Falha ao habilitar o radio");
        return false;
    }
    return true;
}

bool initializeRadio(Print* diagnostics) {
    if (radio != Radio::OFF) return true;
    radio = Radio::STARTING;
    trace = diagnostics;
    esp_bt_io_cap_t io = ESP_BT_IO_CAP_NONE;
    if (!startRadio() || esp_bluedroid_init() != ESP_OK || esp_bluedroid_enable() != ESP_OK ||
        esp_bt_gap_register_callback(onGap) != ESP_OK ||
        esp_bt_dev_set_device_name("ES32Lab") != ESP_OK ||
        esp_bt_gap_set_security_param(ESP_BT_SP_IOCAP_MODE, &io, sizeof(io)) != ESP_OK ||
        esp_bt_gap_set_scan_mode(ESP_BT_CONNECTABLE, ESP_BT_NON_DISCOVERABLE) != ESP_OK) {
        radio = Radio::ERROR;
        return false;
    }
#if ES_JOY_TCQI
    if (!ble.begin(tcqi::kBluetoothName, diagnostics)) {
        radio = Radio::ERROR;
        return false;
    }
#endif
    // A failed listing is not an empty radio. Never drop saved IDs on an
    // incomplete read or overwrite the registry with a partial snapshot.
    const int count = esp_bt_gap_get_bond_device_num();
    bondCount = count;
    if (count < 0 || count > kCapacity ||
        (count && (esp_bt_gap_get_bond_device_list(&bondCount, bonds) != ESP_OK ||
                   count != bondCount))) {
        if (trace) trace->println("Falha ao listar pareamentos Bluetooth");
        radio = Radio::ERROR;
        return false;
    }
    if (trace) trace->printf("Dispositivos pareados: %d\n", bondCount);
    if (!restoreRegistry() || !restorePairings()) {
        if (trace) trace->println("Falha ao ler os cadastros de controle");
        radio = Radio::ERROR;
        return false;
    }
    if (!postToBluetooth(registerClassic, nullptr)) {
        if (trace) trace->println("Falha ao agendar o registro Bluetooth");
        radio = Radio::ERROR;
        return false;
    }
    return true;
}

} // namespace detail
} // namespace esjoy

using namespace esjoy::detail;

void ES_Joystick::pauseDiscovery() {
    if (paused.exchange(true)) return;
    // Invalidate queued Classic candidates, including deferred stack callbacks.
    // A connection that already reserved a slot can still finish.
    discardInquiry = true;
    ++revision;
    if (discovering) esp_bt_gap_cancel_discovery();
#if ES_JOY_TCQI
    ble.stopScan();
#endif
}

void ES_Joystick::resumeDiscovery() {
    paused = false;
}

bool ES_Joystick::discoveryPaused() {
    return paused;
}

bool ES_Joystick::discoveryActive() {
#if ES_JOY_TCQI
    if (ble.scanning()) return true;
#endif
    return discovering;
}

void ES_Joystick::setDiscoveryMode(DiscoveryMode mode) {
    searchMode = mode;
}

ES_Joystick::DiscoveryMode ES_Joystick::discoveryMode() {
    return searchMode;
}

#endif // ES32LAB_HAS_JOYSTICK
