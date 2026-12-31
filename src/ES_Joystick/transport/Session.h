#pragma once
#include "../ES_Joystick.h"
#include "Classic.h"
#include "BluetoothTask.h"
#if ES_JOY_PS4_OUTPUTS
#include "../controllers/PS4/Outputs.h"
#endif
#include "ReportQueue.h"
#if ES_JOY_TCQI
#include "BluetoothBLE.h"
#endif
#include <esp_bt.h>
#include <esp_bt_main.h>
#include <esp_bt_device.h>
#include <esp_gap_bt_api.h>
#include <atomic>

namespace esjoy {
namespace detail {

using namespace esjoy_classic;
using Phase = ES_Joystick::Phase;
using Model = ES_Joystick::Model;
constexpr uint16_t kControlPsm = 0x11, kInterruptPsm = 0x13;
constexpr uint8_t kRx = 1, kTx = 2;
constexpr int kCapacity = 12;
struct Record {
    uint8_t remote[6];
    Model model;
};
extern Record records[kCapacity];
extern portMUX_TYPE sessionLock;
extern std::atomic<uint32_t> forgottenBonds;
bool sameAddress(const uint8_t* a, const uint8_t* b);
bool restorePairings();
bool reservedForBlock(int index); // caller holds sessionLock
void servicePairings();
void rememberBLE(const uint8_t* address);
bool pairingDenied(const uint8_t* address, bool lowEnergy);
void bondRemoved(const uint8_t* address, bool lowEnergy, bool success);
struct Channel {
    uint16_t cid = 0;
    uint8_t ready = 0;
};

constexpr uint8_t kSlots = ES_JOY_PLAYERS;
// The number of player slots is independent of controller ACL capacity.
// A single ACL link caused error 0x09 on outbound MOCUTE B43 connections.
constexpr uint8_t kLinks = kSlots < 2 ? 2 : kSlots;

static_assert(kLinks <= BTDM_CONTROLLER_BR_EDR_MAX_ACL_CONN_LIMIT,
              "Insufficient radio link capacity");
static_assert(kLinks <= CONFIG_BT_ACL_CONNECTIONS, "Insufficient Bluedroid link capacity");
struct Packet {
    uint32_t session;
    uint8_t length;
    uint8_t bytes[78];
};
// Both channels, the generation counter and the queue belong to a single slot.
// The Bluetooth task serializes Classic L2CAP callbacks.
struct Session {
    Channel control, data;
    esp_bd_addr_t address{};
    std::atomic<Model> hint{Model::AUTO};
    std::atomic<Phase> status{Phase::STOPPED};
    std::atomic<uint32_t> generation{1}, drops{0};
    std::atomic<unsigned> peak{0};
    std::atomic<bool> awaitingData{false};
#if ES_JOY_PS4_OUTPUTS
    ps4::Outputs outputs;
    // Only the Bluetooth task reads this channel gate, including legacy clients.
    bool rgbAllowed = false;
    void clearOutputs();
    void stopBeforeClose();
#if ES_JOY_MICROPHONE
    bool receiveAudio(const uint8_t* hid, size_t length);
#endif
#if ES_JOY_TONE
    std::atomic<bool> audioCongested{false};
    void releaseSpeaker(uint32_t expectedGeneration);
    uint8_t sendSpeaker(bool enable, const uint8_t* frames, uint16_t sequence, bool final = false);
#endif
#endif
    std::atomic<bool> closing{false};
    bool initiatedByPad = false;
    QueueHandle_t queue = nullptr;
    uint8_t player = 0;
    bool reserve() {
        Phase available = Phase::SEARCHING;
        return status.compare_exchange_strong(available, Phase::CONNECTING);
    }
    void selectDevice(const uint8_t*, Model);
    bool matchesAddress(const uint8_t*);
    uint8_t remember(Model, uint32_t, uint8_t* identity = nullptr);
    bool ownsChannel(uint16_t);
    void closeSession();
    void onDisconnect(uint16_t, uint8_t);
    void onChannelOpen(uint16_t, uint16_t);
    void openData();
    void markReady(uint16_t, uint8_t);
    void onConfigRequest(uint16_t, Config*);
    void onConfigConfirm(uint16_t, Config*);
    void receive(uint16_t, Header*);
};
extern Session slots[kSlots];
enum class Radio : uint8_t { OFF, STARTING, READY, ERROR };

enum class Request : uint8_t { NONE, SEEN, SCHEDULED };

extern std::atomic<Radio> radio;
extern std::atomic<uint32_t> revision, rejections;
extern std::atomic<bool> discovering, paused, discardInquiry;
extern std::atomic<Request> outgoing;
extern esp_bd_addr_t bonds[kCapacity], candidate;
extern int bondCount;
extern uint32_t candidateRevision;
extern Model candidateHint;
extern Print* trace;
#if ES_JOY_TCQI
extern BluetoothBLE ble;
extern Session* bleSlot;
#endif

// Registry shared between the application task and Bluetooth callbacks.
Model modelByName(const char* s, size_t n);
const char* modelLabel(Model model);
bool isClassicEnabled(Model model);
Model knownModel(const uint8_t* bda);
bool restoreRegistry();

// Session lookup and deferred work on the Bluetooth task.
Session* freeSlot();
bool canScan();
void* makeToken(uint8_t player, uint32_t generation);
Session* sessionFromToken(void* token);
void completeData(void* token);
void expireOpening(void* token);
void expireSession(void* token);
void registerClassic(void*);
void connectCandidate(void*);
void onGap(esp_bt_gap_cb_event_t event, esp_bt_gap_cb_param_t* params);
bool initializeRadio(Print* diagnostics);
void updateDiscovery();

} // namespace detail
} // namespace esjoy
