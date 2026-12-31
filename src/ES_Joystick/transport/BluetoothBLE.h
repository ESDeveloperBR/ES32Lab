#pragma once
#include <Arduino.h>
#include <ES_TimeInterval/ES_TimeInterval.h>
#include <esp_bt_main.h>
#include <esp_gap_ble_api.h>
#include <esp_hidh.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <atomic>
#include <cstring>
#include "ReportQueue.h"

// One BLE HID client shares the Classic radio.
// Only the application task consumes the event queue.
// Keep callbacks short. Event processing is deferred to update().
namespace esjoy {
namespace detail {
bool pairingDenied(const uint8_t* address, bool lowEnergy);
void bondRemoved(const uint8_t* address, bool lowEnergy, bool success);
class BluetoothBLE {
    enum class Phase : uint8_t { STOPPED, STARTING, SEARCHING, OPENING, ACTIVE, ERROR };
    enum class Event : uint8_t { READY, RETRY, STOPPED, STOP_FAILED, TARGET, OPENED, CLOSED, ERROR };
    struct Packet {
        uint8_t length, data[65];
    };
    struct Candidate {
        esp_bd_addr_t address{};
        esp_ble_addr_type_t type{};
        int rssi = 0;
        bool seen = false, ambiguous = false;
    };
    static BluetoothBLE*& instance() {
        static BluetoothBLE* singleton = nullptr;
        return singleton;
    }
    Phase phase = Phase::STOPPED;
    QueueHandle_t events = nullptr, reports = nullptr;
    char name[32]{};
    Candidate candidate;
    esp_bd_addr_t target{};
    esp_ble_addr_type_t type{};
    std::atomic<bool> selected{false}, opening{false};
    std::atomic<uint32_t> drops{0};
    std::atomic<unsigned> peak{0};
    esp_hidh_dev_t* active = nullptr; // Owned by the HID callback.
    ES_TimeInterval interval;
    bool discardScan = false, stopping = false;
    bool scheduled = false, scanActive = false, cancel = false, closeSent = false;
    Print* log = nullptr;

    void notify(Event e) { xQueueSend(events, &e, 0); }
    bool expected(const uint8_t* bda) const {
        return selected.load() && bda && !memcmp(bda, target, sizeof(target));
    }
    // Active scan responses can contain the complete name. A prefix
    // or a truncated name is insufficient to authorize a connection.
    bool exactName(const uint8_t* b, size_t n) const {
        while (n > 1 && b[0] && b[0] < n) {
            const size_t size = b[0] - 1;
            if (b[1] == ESP_BLE_AD_TYPE_NAME_CMPL) {
                const size_t used = size && b[size + 1] == 0 ? size - 1 : size;
                return used == strlen(name) && !memcmp(b + 2, name, used);
            }
            b += size + 2;
            n -= size + 2;
        }
        return false;
    }
    static void onGap(esp_gap_ble_cb_event_t e, esp_ble_gap_cb_param_t* p) {
        auto& t = *instance();
        if (e == ESP_GAP_BLE_REMOVE_BOND_DEV_COMPLETE_EVT) {
            const auto& result = p->remove_bond_dev_cmpl;
            bondRemoved(result.bd_addr, true, result.status == ESP_BT_STATUS_SUCCESS);
        } else if (e == ESP_GAP_BLE_SCAN_PARAM_SET_COMPLETE_EVT) {
            t.notify(p->scan_param_cmpl.status == ESP_BT_STATUS_SUCCESS ? Event::READY
                                                                        : Event::ERROR);
        } else if (e == ESP_GAP_BLE_SCAN_START_COMPLETE_EVT) {
            t.candidate = Candidate{};
            if (p->scan_start_cmpl.status != ESP_BT_STATUS_SUCCESS) t.notify(Event::RETRY);
        } else if (e == ESP_GAP_BLE_SCAN_STOP_COMPLETE_EVT) {
            t.notify(p->scan_stop_cmpl.status == ESP_BT_STATUS_SUCCESS ? Event::STOPPED
                                                                       : Event::STOP_FAILED);
        } else if (e == ESP_GAP_BLE_SCAN_RESULT_EVT) {
            const auto& r = p->scan_rst;
            auto& c = t.candidate;
            if (r.search_evt == ESP_GAP_SEARCH_INQ_CMPL_EVT) {
                if (c.ambiguous && t.log)
                    t.log->println("BLE nome duplicado, deixe apenas um Mini ligado");
                t.notify(c.seen && !c.ambiguous ? Event::TARGET : Event::RETRY);
                return;
            }
            if (r.search_evt != ESP_GAP_SEARCH_INQ_RES_EVT ||
                r.ble_evt_type == ESP_BLE_EVT_NON_CONN_ADV ||
                r.ble_evt_type == ESP_BLE_EVT_DISC_ADV ||
                r.adv_data_len + r.scan_rsp_len > sizeof(r.ble_adv))
                return;
            if (!t.exactName(r.ble_adv, r.adv_data_len) &&
                !t.exactName(r.ble_adv + r.adv_data_len, r.scan_rsp_len))
                return;
            if (pairingDenied(r.bda, true)) return;
            if (c.seen &&
                (c.type != r.ble_addr_type || memcmp(c.address, r.bda, sizeof(c.address)))) {
                c.ambiguous = true;
                return;
            }
            c.seen = true;
            memcpy(c.address, r.bda, sizeof(c.address));
            c.type = r.ble_addr_type;
            c.rssi = r.rssi;
        } else if (e == ESP_GAP_BLE_SEC_REQ_EVT) {
            auto* bda = p->ble_security.ble_req.bd_addr;
            esp_ble_gap_security_rsp(bda, t.expected(bda) && !pairingDenied(bda, true));
        } else if (e == ESP_GAP_BLE_AUTH_CMPL_EVT) {
            const auto& a = p->ble_security.auth_cmpl;
            if (t.log && t.expected(a.bd_addr))
                t.log->printf("BLE autenticacao=%d motivo=%u\n", int(a.success), a.fail_reason);
        }
    }
    static void hid(void* arg, esp_event_base_t, int32_t e, void* data) {
        auto& t = *static_cast<BluetoothBLE*>(arg);
        const auto& p = *static_cast<esp_hidh_event_data_t*>(data);
        if (e == ESP_HIDH_OPEN_EVENT) {
            auto* dev = p.open.dev;
            if (!dev || p.open.status != ESP_OK) {
                t.notify(Event::CLOSED);
                return;
            }
            if (!t.expected(esp_hidh_dev_bda_get(dev)) ||
                esp_hidh_dev_transport_get(dev) != ESP_HID_TRANSPORT_BLE) {
                esp_hidh_dev_close(dev);
                t.notify(Event::CLOSED);
                return;
            }
            t.active = dev;
            if (t.log)
                t.log->printf("BLE HID VID=%04X PID=%04X uso=%u\n", esp_hidh_dev_vendor_id_get(dev),
                              esp_hidh_dev_product_id_get(dev),
                              unsigned(esp_hidh_dev_usage_get(dev)));
            t.notify(Event::OPENED);
        } else if (e == ESP_HIDH_CLOSE_EVENT) {
            // Both IDF 4.4 and 5.x free the device after this HID callback.
            if (!p.close.dev || p.close.dev != t.active) return;
            t.active = nullptr;
            if (t.log) t.log->printf("BLE fim da sessao motivo=%d\n", p.close.reason);
            t.notify(Event::CLOSED);
        } else if (e == ESP_HIDH_INPUT_EVENT) {
            const auto& in = p.input;
            if (!t.active || in.dev != t.active || !in.data || !in.length) return;
            if (in.map_index != 0) return;
            if (in.length > 64 || in.report_id > 255) {
                ++t.drops;
                return;
            }
            Packet pkt{};
            pkt.length = uint8_t(in.length + 1);
            pkt.data[0] = uint8_t(in.report_id);
            memcpy(pkt.data + 1, in.data, in.length);
            enqueueReport(t.reports, pkt, t.peak, t.drops);
        }
    }
    static void openDevice(void* arg) {
        auto& t = *static_cast<BluetoothBLE*>(arg);
        // GATT discovery may block until the remote device responds.
        if (!esp_hidh_dev_open(t.target, ESP_HID_TRANSPORT_BLE, t.type)) t.notify(Event::CLOSED);
        t.opening = false;
        vTaskDelete(nullptr);
    }

public:
    bool begin(const char* exactName, Print* diagnostics) {
        log = diagnostics;
        if (instance() || !exactName || !*exactName || strlen(exactName) >= sizeof(name))
            return false;
        strcpy(name, exactName);
        phase = Phase::ERROR;
        events = xQueueCreate(8, sizeof(Event));
        reports = xQueueCreate(kReportCapacity, sizeof(Packet));
        if (!events || !reports) {
            if (events) vQueueDelete(events);
            if (reports) vQueueDelete(reports);
            events = reports = nullptr;
            return false;
        }
        instance() = this;
        static esp_ble_scan_params_t scan = {
            BLE_SCAN_TYPE_ACTIVE,      BLE_ADDR_TYPE_PUBLIC, BLE_SCAN_FILTER_ALLOW_ALL, 0x50, 0x48,
            BLE_SCAN_DUPLICATE_DISABLE};
        const esp_hidh_config_t cfg = {hid, 4096, this};
        uint8_t io = ESP_IO_CAP_NONE, auth = ESP_LE_AUTH_BOND;
        if (esp_ble_gap_register_callback(onGap) != ESP_OK ||
            esp_ble_gattc_register_callback(esp_hidh_gattc_event_handler) != ESP_OK ||
            esp_ble_gap_set_security_param(ESP_BLE_SM_IOCAP_MODE, &io, sizeof(io)) != ESP_OK ||
            esp_ble_gap_set_security_param(ESP_BLE_SM_AUTHEN_REQ_MODE, &auth, sizeof(auth)) !=
                ESP_OK ||
            esp_hidh_init(&cfg) != ESP_OK || esp_ble_gap_set_scan_params(&scan) != ESP_OK) {
            if (log) log->println("BLE falha ao iniciar host HID");
            return false;
        }
        phase = Phase::STARTING;
        if (log) log->printf("BLE procurando nome exato %s\n", name);
        return true;
    }
    void stopScan() {
        if (!scanActive || discardScan) return;
        // Ignore a target already queued even if resume follows immediately.
        discardScan = true;
        stopping = esp_ble_gap_stop_scanning() == ESP_OK;
    }
    void update(bool allowScan, bool (*reserve)(), bool economy = false) {
        if (!events || phase == Phase::ERROR) return;
        Event e;
        while (xQueueReceive(events, &e, 0) == pdTRUE) {
            if (e == Event::STOPPED || e == Event::STOP_FAILED) {
                if (!stopping) continue;
                stopping = false;
                if (e == Event::STOP_FAILED || !scanActive) continue;
                e = Event::RETRY;
            }
            if (e == Event::RETRY || e == Event::TARGET) {
                if (!scanActive) continue;
                scanActive = false;
                if (discardScan) e = Event::RETRY;
            }
            if (e == Event::ERROR) {
                phase = Phase::ERROR;
                return;
            }
            if (e == Event::TARGET && phase == Phase::SEARCHING) {
                if (!allowScan || pairingDenied(candidate.address, true) || !reserve()) {
                    scheduled = true;
                    interval.resetMillis();
                    continue;
                }
                cancel = closeSent = false;
                phase = Phase::OPENING;
                memcpy(target, candidate.address, sizeof(target));
                type = candidate.type;
                selected = true;
                opening = true;
                if (log) log->printf("BLE abrindo %s RSSI=%d\n", name, candidate.rssi);
                if (xTaskCreate(openDevice, "openHID", 6144, this, 2, nullptr) != pdPASS) {
                    selected = false;
                    opening = false;
                    phase = Phase::SEARCHING;
                    scheduled = true;
                    interval.resetMillis();
                    if (log) log->println("Sem memoria para a tarefa BLE");
                    return;
                }
            } else if (e == Event::OPENED && phase == Phase::OPENING) {
                phase = Phase::ACTIVE;
                if (cancel || pairingDenied(target, true)) disconnect();
                if (log) log->printf("BLE HID conectado %s\n", name);
            } else if (e == Event::READY || e == Event::RETRY || e == Event::CLOSED) {
                if (e == Event::CLOSED && log) log->println("BLE retornando a busca");
                selected = false;
                xQueueReset(reports);
                phase = Phase::SEARCHING;
                scheduled = true;
                interval.resetMillis();
            }
        }
        if (connected() && cancel && !closeSent && interval.intervalMillis(200)) disconnect();
        if (allowScan && phase == Phase::SEARCHING && scheduled && !opening && !stopping &&
            interval.intervalMillis(economy ? 5000 : 450)) {
            discardScan = false;
            scanActive = esp_ble_gap_start_scanning(economy ? 1 : 2) == ESP_OK;
            scheduled = !scanActive;
        }
    }
    bool connected() const { return phase == Phase::ACTIVE; }
    bool closing() const { return cancel; }
    const uint8_t* address() const { return target; }
    bool openingHID() const { return phase == Phase::OPENING; }
    bool scanning() const { return scanActive; }
    bool failed() const { return phase == Phase::ERROR; }
    unsigned takeDrops() { return drops.exchange(0); }
    unsigned reportCount() const { return reports ? uxQueueMessagesWaiting(reports) : 0; }
    unsigned reportPeak() const { return peak.load(); }
    unsigned takePeak() { return peak.exchange(0); }
    void disconnect() {
        cancel = true;
        // Do not use the device pointer outside the HID callback.
        if (connected() && !closeSent) {
            closeSent = esp_ble_gap_disconnect(target) == ESP_OK;
            interval.resetMillis();
        }
    }
    // Caller supplies 65 bytes. Byte zero holds the HID report ID.
    bool read(uint8_t* bytes, uint8_t& n) {
        n = 0;
        Packet pkt;
        if (!bytes || !connected() || cancel || xQueueReceive(reports, &pkt, 0) != pdTRUE) return false;
        n = pkt.length;
        memcpy(bytes, pkt.data, n);
        return true;
    }
};
} // namespace detail
} // namespace esjoy
