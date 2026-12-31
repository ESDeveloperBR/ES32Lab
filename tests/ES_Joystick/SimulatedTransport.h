#pragma once
// Build the host test as one translation unit so the simulated clock,
// queues and callbacks are shared across all production modules.
#define TEST_SESSIONS 1
#include "core/DeviceRegistry.cpp"
#include "core/Pairing.cpp"
#include "transport/BluetoothClassic.cpp"
#include "transport/Radio.cpp"
#include "controllers/PS4/LightBar.cpp"
#include "ES_Joystick.cpp"
#include "ProfileTests.h"
#include <stdio.h>

namespace bench {
constexpr unsigned N = ES_JOY_PLAYERS;
static ES_Joystick pads[N];
static esp_bd_addr_t addresses[N + 1];
static unsigned miniIndex; // N means PS4 controllers only.
static esjoy_classic::Callbacks* cb;
static uint16_t connectResult;
static unsigned tx[N];
#ifdef TEST_PS4_SENSORS
static unsigned extendedRequests;
#endif
#ifdef TEST_PS4_OUTPUTS
#ifdef TEST_PS4_TONE
static uint8_t lastReport[N][335];
static uint16_t lastLength[N];
static uint8_t sendResult = 1;
#else
static uint8_t lastReport[N][79];
#endif
static bool failNextAllocation;
#endif
static struct Action {
    void (*fn)(void*);
    void* arg;
} pending[32];
static unsigned pendingCount;
static bool deferCallbacks;
#if ESP_IDF_VERSION_MAJOR == 5
static bool missingThread, rejectPosts;
static unsigned postAttempts;
#endif
static uint16_t controlId(unsigned i) {
    return 0x50 + i;
}
static uint16_t dataId(unsigned i) {
    return 0x60 + i;
}
static void pollPlayers() {
    for (auto& j : pads)
        j.update();
}
static void flushCallbacks() {
    deferCallbacks = false;
    for (unsigned i = 0; i < pendingCount; ++i)
        pending[i].fn(pending[i].arg);
    pendingCount = 0;
}
static bool openChannel(unsigned i, bool data) {
    uint16_t cid = data ? dataId(i) : controlId(i);
    cb->incoming(addresses[i], cid, data ? 0x13 : 0x11, 1);
    if (connectResult) return false;
    esjoy_classic::Config cfg{};
    cb->request(cid, &cfg);
    cb->configured(cid, &cfg);
    return true;
}
static void injectPacket(unsigned i, const uint8_t* bytes, size_t n) {
    using esjoy_classic::Header;
    Header* h = static_cast<Header*>(calloc(1, sizeof(Header) + 4 + n));
    assert(h);
    h->offset = 3;
    h->length = uint16_t(1 + n);
    auto* p = reinterpret_cast<uint8_t*>(h + 1) + h->offset;
    p[0] = 0xA1;
    memcpy(p + 1, bytes, n);
    cb->input(dataId(i), h);
}
static void sendButton(unsigned i, bool pressed, bool extended = false) {
    using namespace ProfileTests;
    if (i == miniIndex) {
        injectPacket(i, pressed ? gameX : center, 9);
        return;
    }
    uint8_t report[] = {
        1, 128, 128, 128, 128, uint8_t(pressed ? 0x28 : 8), 0, 0, uint8_t(10 + i), uint8_t(200 - i)};
    if (!extended) {
        injectPacket(i, report, sizeof(report));
        return;
    }
    uint8_t ext[78] = {0x11, 0x80};
    memcpy(ext + 3, report + 1, 9);
    injectPacket(i, ext, sizeof(ext));
}
static void dispatch(esjoy_classic::Action action, void* context) {
    if (!deferCallbacks) {
        action(context);
        return;
    }
    assert(pendingCount < 32);
    pending[pendingCount++] = {action, context};
}
} // namespace bench
namespace esjoy_classic {
#if ESP_IDF_VERSION_MAJOR == 5
struct osi_thread {};
static osi_thread btu;
#endif
extern "C" {
#if ESP_IDF_VERSION_MAJOR == 4
void bta_dmexecutecallback(Action action, void* context) {
    bench::dispatch(action, context);
}
#else
osi_thread* btu_get_current_thread() {
    return bench::missingThread ? nullptr : &btu;
}
bool osi_thread_post(osi_thread* thread, Action action, void* context, int queue, uint32_t timeout) {
    assert(thread == &btu && !bench::missingThread && action && queue == 0 && timeout == 0);
    ++bench::postAttempts;
    if (bench::rejectPosts) return false;
    bench::dispatch(action, context);
    return true;
}
#endif
uint16_t L2CA_Register(uint16_t psm, Callbacks* callbacks) {
    bench::cb = callbacks;
    return psm;
}
uint16_t L2CA_ConnectReq(uint16_t, uint8_t*) {
    return 0;
}
bool L2CA_ConnectRsp(uint8_t*, uint8_t, uint16_t, uint16_t result, uint16_t) {
    bench::connectResult = result;
    return true;
}
bool L2CA_ConfigReq(uint16_t, Config*) {
    return true;
}
bool L2CA_ConfigRsp(uint16_t, Config*) {
    return true;
}
bool L2CA_DisconnectRsp(uint16_t) {
    return true;
}
bool L2CA_DisconnectReq(uint16_t) {
    return true;
}
bool BTM_SetSecurityLevel(bool, const char*, uint8_t, uint16_t, uint16_t, uint32_t, uint32_t) {
    return true;
}
void* osi_calloc_func(size_t n) {
#ifdef TEST_PS4_OUTPUTS
    if (bench::failNextAllocation) {
        bench::failNextAllocation = false;
        return nullptr;
    }
#endif
    return calloc(1, n);
}
void osi_free_func(void* p) {
    free(p);
}
uint8_t L2CA_DataWrite(uint16_t cid, Header* h) {
    using namespace bench;
#if defined(TEST_PS4_SENSORS)
    if (cid == controlId(0)) {
        const auto* bytes = reinterpret_cast<uint8_t*>(h + 1) + h->offset;
        assert(h->length == 2 && bytes[0] == 0x43 && bytes[1] == 0x02);
        ++extendedRequests;
        free(h);
        return 1;
    }
#endif
    const unsigned i = cid - dataId(0);
    assert(i < N && i != miniIndex);
    auto* b = reinterpret_cast<uint8_t*>(h + 1) + h->offset;
#ifdef TEST_PS4_OUTPUTS
#ifdef TEST_PS4_TONE
    assert(h->length == 79 || h->length == 335);
    lastLength[i] = h->length;
#else
    assert(h->length == sizeof(lastReport[i]));
#endif
    memcpy(lastReport[i], b, h->length);
#else
    const auto color = esjoy::PlayerColor::defaultFor(i + 1);
    assert(h->length == 79 && b[9] == color.r && b[10] == color.g && b[11] == color.b);
#endif
    ++tx[i];
    free(h);
#ifdef TEST_PS4_TONE
    return sendResult;
#else
    return 1;
#endif
}
}
} // namespace esjoy_classic
extern "C" char* BTM_SecReadDevName(uint8_t* address) {
    static char mini[] = "MOCUTE-032", ps[] = "Wireless Controller";
    return address[5] == bench::miniIndex + 1 && bench::miniIndex < bench::N ? mini : ps;
}
