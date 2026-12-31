#include "Support.h"
#if ES32LAB_HAS_JOYSTICK

#include "../transport/Session.h"
#include <nvs.h>
#include <stdlib.h>

namespace esjoy {
namespace detail {
namespace manager {
using Status = ES_Joystick::PairingStatus;
constexpr unsigned capacity = ES_Joystick::pairingCapacity();
static_assert(capacity == 2 * kCapacity && capacity <= 32, "Pairing index layout changed");

// Keep the Classic record format and the meaning of deviceId() unchanged.
// A block owns its index even when the corresponding bond has been removed.
Record lowEnergy[kCapacity]{};
Record blocks[capacity]{};
Record& registration(unsigned index) {
    return index < kCapacity ? records[index] : lowEnergy[index - kCapacity];
}
bool present(const Record& item) { return item.model != Model::AUTO; }
bool matches(const Record& item, const uint8_t* address, bool bleDevice) {
    return present(item) && (item.model == Model::TCQI) == bleDevice &&
           sameAddress(item.remote, address);
}

enum class Operation : uint8_t { Block, Allow, Forget };
enum class Step : uint8_t { Start, Closing, Removing };
enum class Reply : uint8_t { Idle, Waiting, Success, Failure };
struct RequestState {
    Status status = Status::IDLE;
    Operation operation = Operation::Forget;
    Step step = Step::Start;
    uint32_t remaining = 0;
    unsigned index = 0;
    Record target{};
    Reply reply = Reply::Idle;
    ES_TimeInterval timer;
    bool posted = false;
} job;

// The sketch owns the registry. GAP and BTU callbacks only read the filter
// and deliver the result for the exact address and transport under sessionLock.
bool readTable(nvs_handle_t ns, const char* key, Record* table, size_t size) {
    size_t n = size;
    auto result = nvs_get_blob(ns, key, table, &n);
    return result == ESP_ERR_NVS_NOT_FOUND || (result == ESP_OK && n == size);
}
bool writeTable(const char* key, const Record* table, size_t size) {
    nvs_handle_t ns;
    if (nvs_open("esjoy11", NVS_READWRITE, &ns) != ESP_OK) return false;
    const bool saved = nvs_set_blob(ns, key, table, size) == ESP_OK && nvs_commit(ns) == ESP_OK;
    nvs_close(ns);
    return saved;
}
// Publish a change only after the complete table was committed. Never take
// the spinlock into NVS, a GAP call, or the Bluetooth task scheduler.
bool storeBlock(unsigned index, const Record& value) {
    Record next[capacity];
    memcpy(next, blocks, sizeof(next));
    next[index] = value;
    if (!writeTable("blocks_v1", next, sizeof(next))) return false;
    portENTER_CRITICAL(&sessionLock);
    blocks[index] = value;
    portEXIT_CRITICAL(&sessionLock);
    ++revision;
    return true;
}
bool storeRegistration(unsigned index, const Record& value) {
    const bool classic = index < kCapacity;
    Record next[kCapacity];
    memcpy(next, classic ? records : lowEnergy, sizeof(next));
    next[index % kCapacity] = value;
    if (!writeTable(classic ? "perfis_v1" : "ble_v1", next, sizeof(next))) return false;
    portENTER_CRITICAL(&sessionLock);
    registration(index) = value;
    portEXIT_CRITICAL(&sessionLock);
    return true;
}

uint8_t findIndex(const uint8_t* address, bool bleDevice) {
    const unsigned start = bleDevice ? kCapacity : 0;
    for (unsigned i = start; i < start + kCapacity; ++i)
        if (matches(registration(i), address, bleDevice)) return i + 1;
    return 0;
}

Session* active(const Record& item, uint32_t& session) {
    for (auto& slot : slots) {
        const auto generation = slot.generation.load();
        if (slot.status != Phase::CONNECTED && slot.status != Phase::CONNECTING) continue;
        bool found = false;
#if ES_JOY_TCQI
        if (&slot == bleSlot) found = matches(item, ble.address(), true);
        else
#endif
        if (item.model != Model::TCQI) found = slot.matchesAddress(item.remote);
        if (found && generation == slot.generation.load()) {
            session = generation;
            return &slot;
        }
    }
    return nullptr;
}

bool submit(Operation operation, uint8_t id, bool all = false) {
    if (radio != Radio::READY || job.status == Status::BUSY ||
        (!all && (!id || id > capacity))) return false;
    uint32_t mask = 0;
    for (unsigned i = 0; i < capacity; ++i) {
        if (!all && id != i + 1) continue;
        const bool registered = present(registration(i)), blocked = present(blocks[i]);
#if !ES_JOY_TCQI
        if (operation == Operation::Forget && registered && i >= kCapacity) return false;
#endif
        if (operation == Operation::Allow ? blocked :
            registered && (operation != Operation::Block || !blocked))
            mask |= 1u << i;
    }
    if (!mask) return false;
    job.operation = operation;
    job.step = Step::Start;
    job.status = Status::BUSY;
    portENTER_CRITICAL(&sessionLock);
    job.remaining = mask;
    portEXIT_CRITICAL(&sessionLock);
    ++revision;
    return true;
}
void finish(bool ok) {
    portENTER_CRITICAL(&sessionLock);
    job.remaining = ok ? job.remaining & ~(1u << job.index) : 0;
    job.reply = Reply::Idle;
    portEXIT_CRITICAL(&sessionLock);
    job.step = Step::Start;
    if (!job.remaining) job.status = ok ? Status::DONE : Status::ERROR;
}

// Never delete an arbitrary GAP entry. Query the actual bond list for this
// controller only. Some BLE remotes connect without retaining a bond.
enum class Bond : uint8_t { Absent, Present, Error };
Bond lookup(const Record& item) {
    const bool bleDevice = item.model == Model::TCQI;
    int count;
    size_t stride;
#if ES_JOY_TCQI
    if (bleDevice) {
        count = esp_ble_get_bond_device_num();
        stride = sizeof(esp_ble_bond_dev_t);
    } else
#else
    if (bleDevice) return Bond::Error;
#endif
    {
        count = esp_bt_gap_get_bond_device_num();
        stride = sizeof(esp_bd_addr_t);
    }
    if (!count) return Bond::Absent;
    if (count < 0 || count > 255) return Bond::Error;
    const int limit = count;
    void* list = calloc(count, stride);
    if (!list) return Bond::Error;
    Bond result = Bond::Error;
#if ES_JOY_TCQI
    if (bleDevice) {
        auto* entries = static_cast<esp_ble_bond_dev_t*>(list);
        if (esp_ble_get_bond_device_list(&count, entries) == ESP_OK && count == limit) {
            result = Bond::Absent;
            for (int i = 0; i < count; ++i)
                if (sameAddress(item.remote, entries[i].bd_addr)) result = Bond::Present;
        }
    } else
#endif
    {
        auto* entries = static_cast<esp_bd_addr_t*>(list);
        if (esp_bt_gap_get_bond_device_list(&count, entries) == ESP_OK && count == limit) {
            result = Bond::Absent;
            for (int i = 0; i < count; ++i)
                if (sameAddress(item.remote, entries[i])) result = Bond::Present;
        }
    }
    free(list);
    return result;
}
void clearRegistration() {
    if (job.target.model != Model::TCQI) {
        for (int i = 0; i < bondCount; ++i)
            if (sameAddress(job.target.remote, bonds[i])) forgottenBonds.fetch_or(1u << i);
    }
    finish(storeRegistration(job.index, Record{}));
}
void startRemoval() {
    const auto bond = lookup(job.target);
    if (bond == Bond::Error) return finish(false);
    if (bond == Bond::Absent) return clearRegistration();
    job.step = Step::Removing;
    job.timer.resetMillis();
    portENTER_CRITICAL(&sessionLock);
    job.reply = Reply::Waiting;
    portEXIT_CRITICAL(&sessionLock);
    int result;
#if ES_JOY_TCQI
    if (job.target.model == Model::TCQI) result = esp_ble_remove_bond_device(job.target.remote);
    else
#endif
    result = esp_bt_gap_remove_bond_device(job.target.remote);
    if (result != ESP_OK) finish(false);
}
} // namespace manager

bool reservedForBlock(int index) { return manager::present(manager::blocks[index]); }
bool restorePairings() {
    using namespace manager;
    nvs_handle_t ns;
    auto result = nvs_open("esjoy11", NVS_READONLY, &ns);
    if (result == ESP_ERR_NVS_NOT_FOUND) return true;
    if (result != ESP_OK) return false;
    const bool ok = readTable(ns, "blocks_v1", blocks, sizeof(blocks)) &&
                    readTable(ns, "ble_v1", lowEnergy, sizeof(lowEnergy));
    nvs_close(ns);
    if (!ok) return false;
    for (unsigned i = 0; i < capacity; ++i) {
        const auto& item = registration(i);
        if (i >= kCapacity && present(item) && item.model != Model::TCQI) return false;
        if (!present(blocks[i])) continue;
        if (i < kCapacity ? (blocks[i].model != Model::PS4 && blocks[i].model != Model::MINI)
                          : blocks[i].model != Model::TCQI) return false;
        if (present(item) && !matches(item, blocks[i].remote, i >= kCapacity)) return false;
    }
    return true;
}
void rememberBLE(const uint8_t* address) {
    using namespace manager;
    if (findIndex(address, true) || pairingDenied(address, true)) return;
    Record item{};
    item.model = Model::TCQI;
    memcpy(item.remote, address, 6);
    for (unsigned i = kCapacity; i < capacity; ++i) {
        if (present(registration(i)) || present(blocks[i])) continue;
        if (!storeRegistration(i, item) && trace) trace->println("Falha no cadastro BLE");
        return;
    }
    if (trace) trace->println("Cadastro BLE cheio");
}

bool pairingDenied(const uint8_t* address, bool lowEnergy) {
    bool denied = false;
    const unsigned start = lowEnergy ? kCapacity : 0;
    portENTER_CRITICAL(&sessionLock);
    for (unsigned i = start; i < start + kCapacity; ++i) {
        if (manager::matches(manager::blocks[i], address, lowEnergy) ||
            ((manager::job.remaining & (1u << i)) &&
             manager::matches(manager::registration(i), address, lowEnergy))) {
            denied = true;
            break;
        }
    }
    portEXIT_CRITICAL(&sessionLock);
    return denied;
}
void bondRemoved(const uint8_t* address, bool lowEnergy, bool success) {
    using namespace manager;
    portENTER_CRITICAL(&sessionLock);
    if (job.reply == Reply::Waiting && matches(job.target, address, lowEnergy))
        job.reply = success ? Reply::Success : Reply::Failure;
    portEXIT_CRITICAL(&sessionLock);
}

void servicePairings() {
    using namespace manager;
    if (job.status != Status::BUSY) return;
    if (radio == Radio::ERROR) return finish(false);
    if (job.step == Step::Start) {
        job.index = 0;
        while (!(job.remaining & (1u << job.index))) ++job.index;
        if (job.operation == Operation::Allow) return finish(storeBlock(job.index, Record{}));
        job.target = registration(job.index);
        if (job.operation == Operation::Block && !storeBlock(job.index, job.target))
            return finish(false);
        job.posted = false;
        job.timer.resetMillis();
        job.step = Step::Closing;
    }
    if (job.timer.intervalMillis(5000)) return finish(false);
    if (job.step == Step::Closing) {
        uint32_t generation;
        auto* slot = active(job.target, generation);
        if (slot) {
            if (job.posted) return;
#if ES_JOY_TCQI
            if (slot == bleSlot) {
                ble.disconnect();
                job.posted = true; // The BLE client retries a refused close on its own timer.
                return;
            }
#endif
            job.posted = postToBluetooth(expireSession, makeToken(slot->player, generation));
            return;
        }
        if (job.operation == Operation::Block) return finish(true);
        return startRemoval();
    }
    portENTER_CRITICAL(&sessionLock);
    const auto reply = job.reply;
    portEXIT_CRITICAL(&sessionLock);
    if (reply == Reply::Failure) return finish(false);
    if (reply == Reply::Success && lookup(job.target) == Bond::Absent) clearRegistration();
}
} // namespace detail
} // namespace esjoy

using namespace esjoy::detail;

bool ES_Joystick::pairing(uint8_t id, Pairing& out) {
    out = Pairing{};
    if (radio != Radio::READY || !id || id > pairingCapacity()) return false;
    const auto& item = manager::registration(id - 1);
    const auto& denied = manager::blocks[id - 1];
    if (!manager::present(item) && !manager::present(denied)) return false;
    out.id = id;
    out.registered = manager::present(item);
    out.blocked = manager::present(denied);
    out.model = out.registered ? item.model : denied.model;
    uint32_t generation;
    auto* slot = manager::active(out.registered ? item : denied, generation);
    if (slot && slot->status == Phase::CONNECTED) out.player = slot->player;
    return true;
}

uint8_t ES_Joystick::pairingId() const {
    if (!connected() || !player_) return 0;
    auto& slot = slots[player_ - 1];
    if (slot.status != Phase::CONNECTED || slot.generation != generation_) return 0;
    uint8_t id = deviceId_;
#if ES_JOY_TCQI
    if (&slot == bleSlot) id = manager::findIndex(ble.address(), true);
#endif
    if (!id || id > pairingCapacity()) return 0;
    const auto& item = manager::registration(id - 1);
    uint32_t session = 0;
    return manager::active(item, session) == &slot && session == generation_ ? id : 0;
}

ES_Joystick::PairingStatus ES_Joystick::pairingStatus() { return manager::job.status; }
bool ES_Joystick::forget() { return forget(pairingId()); }
bool ES_Joystick::forget(uint8_t id) { return manager::submit(manager::Operation::Forget, id); }
bool ES_Joystick::forgetAll() { return manager::submit(manager::Operation::Forget, 0, true); }
bool ES_Joystick::block(uint8_t id) { return manager::submit(manager::Operation::Block, id); }
bool ES_Joystick::unblock(uint8_t id) { return manager::submit(manager::Operation::Allow, id); }
bool ES_Joystick::block() {
    const auto id = pairingId();
    if (!block(id)) return false;
    lastBlock_ = id;
    memcpy(lastAddress_, manager::registration(id - 1).remote, sizeof(lastAddress_));
    return true;
}
bool ES_Joystick::unblock() {
    if (!lastBlock_ || !sameAddress(lastAddress_, manager::blocks[lastBlock_ - 1].remote))
        return false;
    return unblock(lastBlock_);
}

#endif // ES32LAB_HAS_JOYSTICK
