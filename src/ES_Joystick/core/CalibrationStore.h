#pragma once
#include "Calibration.h"
#include <nvs.h>
#include <string.h>

namespace esjoy {
namespace detail {

// A separate namespace. Never depend on a player number or a reusable registry ID.
class CalibrationStore {
    struct Record {
        uint8_t version = 1;
        Model model = Model::AUTO;
        Calibration settings;
    };
    static_assert(sizeof(Record) == 22, "Update the versioned calibration format");
    char key_[13]{};

public:
    explicit CalibrationStore(const uint8_t* identity) {
        constexpr char hex[] = "0123456789abcdef";
        for (unsigned i = 0; i < 6; ++i) {
            key_[2 * i] = hex[identity[i] >> 4];
            key_[2 * i + 1] = hex[identity[i] & 15];
        }
    }
    bool load(Model model, Calibration& settings) const {
        nvs_handle_t nvs;
        if (nvs_open("esjoycal", NVS_READONLY, &nvs) != ESP_OK) return false;
        Record record;
        size_t size = sizeof(record);
        const auto result = nvs_get_blob(nvs, key_, &record, &size);
        nvs_close(nvs);
        if (result != ESP_OK || size != sizeof(record) || record.version != 1 ||
            record.model != model || !record.settings.valid()) return false;
        settings = record.settings;
        return true;
    }
    bool save(Model model, const Calibration& settings) const {
        if (!settings.valid()) return false;
        nvs_handle_t nvs;
        if (nvs_open("esjoycal", NVS_READWRITE, &nvs) != ESP_OK) return false;
        Record record;
        record.model = model;
        record.settings = settings;
        const bool ok = nvs_set_blob(nvs, key_, &record, sizeof(record)) == ESP_OK &&
                        nvs_commit(nvs) == ESP_OK;
        nvs_close(nvs);
        return ok;
    }
    bool erase() const {
        nvs_handle_t nvs;
        if (nvs_open("esjoycal", NVS_READWRITE, &nvs) != ESP_OK) return false;
        const auto result = nvs_erase_key(nvs, key_);
        const bool ok = result == ESP_ERR_NVS_NOT_FOUND ||
                        (result == ESP_OK && nvs_commit(nvs) == ESP_OK);
        nvs_close(nvs);
        return ok;
    }
};

} // namespace detail
} // namespace esjoy
