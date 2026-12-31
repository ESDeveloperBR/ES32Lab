// Exercise the exact on-flash CP11-CP15 records using synthetic addresses.
// Typed overloads replace the generic NVS stubs in this test only.
#include "stub/TestBench.h"

namespace fixture {
uint8_t saved[12 * 7] = {};
uint8_t legacy[64 + 6] = {};
unsigned writes = 0;
unsigned commits = 0;
bool truncated = false;
} // namespace fixture

static int nvs_open(const char* ns, int mode, nvs_handle_t* handle) {
    if (!strcmp(ns, "esjoy11"))
        *handle = mode == NVS_READONLY ? 1 : 3;
    else if (!strcmp(ns, "esjoyps4") && mode == NVS_READONLY)
        *handle = 2;
    else
        return ESP_ERR_NVS_NOT_FOUND;
    return ESP_OK;
}
static int nvs_get_blob(nvs_handle_t handle, const char* key, void* data, size_t* length) {
    using namespace fixture;
    if (handle == 1 && !strcmp(key, "perfis_v1") && *length == sizeof(saved)) {
        if (truncated) --*length;
        memcpy(data, saved, *length);
    } else if (handle == 2 && !strcmp(key, "ultimo_v1") && *length == sizeof(legacy)) {
        memcpy(data, legacy, *length);
    } else
        return ESP_ERR_NVS_NOT_FOUND;
    return ESP_OK;
}
static int nvs_set_blob(nvs_handle_t handle, const char* key, const void* data, size_t length) {
    using namespace fixture;
    if (handle != 3 || strcmp(key, "perfis_v1") || length != sizeof(saved)) return -1;
    memcpy(saved, data, length);
    ++writes;
    return ESP_OK;
}
static int nvs_commit(nvs_handle_t handle) {
    if (handle != 3) return -1;
    ++fixture::commits;
    return ESP_OK;
}
#include "SimulatedTransport.h"

int main() {
    using namespace esjoy::detail;
    using namespace fixture;
    unsigned total = 0;
#define CHECK(test)                                                                                  \
    do {                                                                                             \
        if (!(test)) {                                                                               \
            printf("registry.cpp line %d\n", __LINE__);                                              \
            return 1;                                                                                \
        }                                                                                            \
        ++total;                                                                                     \
    } while (0)
    static_assert(ES_JOY_PLAYERS == 2, "The CP15 player count flag must still work.");
    static_assert(sizeof(records) == sizeof(saved), "NVS record size changed");
    bondCount = 4;
    for (int i = 0; i < bondCount; ++i)
        bonds[i][5] = uint8_t(i + 1);
    saved[5] = 1;
    saved[6] = 1; // Slot 1, Mini
    saved[12] = 9;
    saved[13] = 2; // Slot 2, no matching bond
    saved[19] = 3;
    saved[20] = 2; // Slot 3, PS4
    saved[26] = 4;
    saved[27] = 99; // Invalid model
    memcpy(legacy, "Wireless Controller", 19);
    legacy[69] = 2;
    restoreRegistry();
    CHECK(records[0].model == Model::MINI && knownModel(bonds[0]) == Model::MINI);
    CHECK(records[1].model == Model::AUTO);
    CHECK(records[2].model == Model::PS4 && knownModel(bonds[2]) == Model::PS4);
    CHECK(records[3].model == Model::AUTO);
    CHECK(history[1] == Model::PS4);
    CHECK(writes == 0 && commits == 0);

    auto& link = slots[0];
    link.selectDevice(bonds[2], Model::PS4);
    link.status = Phase::CONNECTED;
    CHECK(link.remember(Model::PS4, link.generation) == 3);
    CHECK(writes == 0);
    link.selectDevice(bonds[1], Model::PS4);
    CHECK(link.remember(Model::PS4, link.generation + 1) == 0);
    CHECK(link.remember(Model::PS4, link.generation) == 2);
    CHECK(writes == 1 && commits == 1);
    CHECK(saved[5] == 1 && saved[6] == 1 && saved[12] == 2 && saved[13] == 2);
    CHECK(saved[19] == 3 && saved[20] == 2 && saved[27] == 0);
    for (auto& record : records)
        record = {};
    restoreRegistry();
    CHECK(records[1].model == Model::PS4 && link.remember(Model::PS4, link.generation) == 2);
    truncated = true;
    restoreRegistry();
    CHECK(records[0].model == Model::AUTO && records[2].model == Model::AUTO);
    CHECK(writes == 1 && commits == 1);
    printf("CP15 registry compatibility total=%u\n", total);
    return 0;
}
