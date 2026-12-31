#include "Support.h"
#if ES32LAB_HAS_JOYSTICK

#include "../transport/Session.h"
#include <nvs.h>

namespace esjoy {
namespace detail {

extern "C" char* BTM_SecReadDevName(uint8_t*);
esp_bd_addr_t bonds[kCapacity];
int bondCount = 0;

portMUX_TYPE sessionLock = portMUX_INITIALIZER_UNLOCKED;

Model modelByName(const char* s, size_t n) {
    if (!s || !n) return Model::AUTO;
#if ES_JOY_MINI
    const auto& mini = mocute032::kBluetoothName;
    if (n >= sizeof(mini) - 1 && !memcmp(s, mini, sizeof(mini) - 1)) return Model::MINI;
#endif
#if ES_JOY_PS4
    const auto& ps = ps4::kBluetoothName;
    if (n == sizeof(ps) - 1 && !memcmp(s, ps, sizeof(ps) - 1)) return Model::PS4;
#endif
    return Model::AUTO;
}

const char* modelLabel(Model model) {
    if (model == Model::TCQI) return "TCQI";
    return model == Model::MINI ? "MOCUTE-032" : model == Model::PS4 ? "PS4" : "Auto";
}
bool isClassicEnabled(Model m) {
    return (ES_JOY_MINI && m == Model::MINI) || (ES_JOY_PS4 && m == Model::PS4);
}

// Bluedroid owns the bonds. Keep the CP11 record layout, local number and keys.
// Only persist a profile after the first valid input report.
static_assert(sizeof(Record) == 7, "CP11 registry records must remain 7 bytes");
Record records[kCapacity]{};
std::atomic<uint32_t> forgottenBonds{0};
Model history[kCapacity]{};
bool sameAddress(const uint8_t* a, const uint8_t* b) {
    return memcmp(a, b, 6) == 0;
}

bool restoreRegistry() {
    nvs_handle_t ns;
    const auto opened = nvs_open("esjoy11", NVS_READONLY, &ns);
    if (opened == ESP_OK) {
        size_t n = sizeof(records);
        const auto loaded = nvs_get_blob(ns, "perfis_v1", records, &n);
        nvs_close(ns);
        if (loaded != ESP_OK || n != sizeof(records)) {
            memset(records, 0, sizeof(records));
            if (loaded != ESP_ERR_NVS_NOT_FOUND) return false;
        }
    } else if (opened != ESP_ERR_NVS_NOT_FOUND) return false;
    // Accept the last PS4 saved by CP04 through CP10.
    struct LegacyRecord {
        char name[64];
        uint8_t remote[6];
    } legacy{};
    if (nvs_open("esjoyps4", NVS_READONLY, &ns) == ESP_OK) {
        size_t n = sizeof(legacy);
        if (nvs_get_blob(ns, "ultimo_v1", &legacy, &n) == ESP_OK && n == sizeof(legacy) &&
            modelByName(legacy.name, strnlen(legacy.name, 64)) == Model::PS4) {
            for (int i = 0; i < bondCount; ++i)
                if (sameAddress(legacy.remote, bonds[i])) history[i] = Model::PS4;
        }
        nvs_close(ns);
    }
    // Discard stale records when the corresponding Bluetooth bond no longer exists.
    for (auto& item : records) {
        bool present = false;
        for (int i = 0; i < bondCount; ++i)
            present |= sameAddress(item.remote, bonds[i]);
        if (!present || (item.model != Model::MINI && item.model != Model::PS4)) item = {};
    }
    return true;
}

Model knownModel(const uint8_t* bda) {
    Model m = Model::AUTO;
    portENTER_CRITICAL(&sessionLock);
    for (const auto& reg : records)
        if (isClassicEnabled(reg.model) && sameAddress(reg.remote, bda)) {
            m = reg.model;
            break;
        }
    portEXIT_CRITICAL(&sessionLock);
    if (m != Model::AUTO) return m;
    for (int i = 0; i < bondCount; ++i)
        if (!(forgottenBonds.load() & (1u << i)) && sameAddress(bonds[i], bda)) {
            if (isClassicEnabled(history[i])) return history[i];
            const char* s = BTM_SecReadDevName(bonds[i]);
            if (s) return modelByName(s, strnlen(s, 64));
        }
    return Model::AUTO;
}

void Session::selectDevice(const uint8_t* bda, Model m) {
    portENTER_CRITICAL(&sessionLock);
    memcpy(address, bda, sizeof(address));
    hint = m;
    ++revision;
    portEXIT_CRITICAL(&sessionLock);
}

bool Session::matchesAddress(const uint8_t* bda) {
    portENTER_CRITICAL(&sessionLock);
    const bool ok = hint != Model::AUTO && hint != Model::TCQI && sameAddress(bda, address);
    portEXIT_CRITICAL(&sessionLock);
    return ok;
}

uint8_t Session::remember(Model model, uint32_t session, uint8_t* identity) {
    int index = -1, available = -1;
    bool save = false;
    portENTER_CRITICAL(&sessionLock);
    if (generation == session && status == Phase::CONNECTED) {
        // Snapshot the physical identity under the same lock as the registration.
        if (identity) memcpy(identity, address, sizeof(address));
        for (int i = 0; i < kCapacity; ++i) {
            if (records[i].model == Model::AUTO) {
                if (available < 0 && !reservedForBlock(i)) available = i;
            } else if (sameAddress(records[i].remote, address)) {
                index = i;
                break;
            }
        }
        if (index < 0) index = available;
        if (index >= 0 && records[index].model != model) {
            memcpy(records[index].remote, address, 6);
            records[index].model = model;
            save = true;
        }
    }
    portEXIT_CRITICAL(&sessionLock);
    if (save) {
        nvs_handle_t ns;
        auto err = nvs_open("esjoy11", NVS_READWRITE, &ns);
        if (err == ESP_OK) {
            err = nvs_set_blob(ns, "perfis_v1", records, sizeof(records));
            if (err == ESP_OK) err = nvs_commit(ns);
            nvs_close(ns);
        }
        if (trace) trace->printf("Cadastro %d NVS %s\n", index + 1, esp_err_to_name(err));
    }
    return uint8_t(index + 1);
}

} // namespace detail
} // namespace esjoy

#endif // ES32LAB_HAS_JOYSTICK
