#pragma once
#include <esp_idf_version.h>
#include <stdint.h>
#if !defined(CONFIG_IDF_TARGET_ESP32) || \
    !((ESP_IDF_VERSION_MAJOR == 4 && ESP_IDF_VERSION_MINOR == 4) || \
      (ESP_IDF_VERSION_MAJOR == 5 && ESP_IDF_VERSION_MINOR >= 1))
#error "ES_Joystick requires the original ESP32 with Arduino-ESP32 2.x (IDF 4.4) or 3.x (IDF 5.1+)."
#endif

// Arduino links Bluedroid without shipping all of its internal headers.
// Keep these declarations in sync with stack/l2c_api.h, stack/btm_api.h
// and osi/allocator.h. Callback ordering is shared by IDF 4.4 and 5.x.
namespace esjoy_classic {
struct Header {
    uint16_t event, length, offset, layer;
};
// Only result is read. All optional fields are zero-initialized.
struct alignas(4) Config {
    uint16_t result;
    uint8_t options[126];
};
struct Callbacks {
    void (*incoming)(uint8_t*, uint16_t, uint16_t, uint8_t);
    void (*connected)(uint16_t, uint16_t);
    void (*pending)(uint16_t);
    void (*request)(uint16_t, Config*);
    void (*configured)(uint16_t, Config*);
    void (*disconnected)(uint16_t, bool);
    void (*closed)(uint16_t, uint16_t);
    void (*qos)(uint8_t*);
    void (*input)(uint16_t, Header*);
    void (*congestion)(uint16_t, bool);
    void (*sent)(uint16_t, uint16_t);
};
static_assert(sizeof(Header) == 8, "Unexpected BT_HDR layout");
static_assert(sizeof(Callbacks) == 11 * sizeof(void (*)()), "Unexpected L2CAP callbacks");
extern "C" {
uint16_t L2CA_Register(uint16_t psm, Callbacks* callbacks);
uint16_t L2CA_ConnectReq(uint16_t psm, uint8_t* addr);
bool L2CA_ConnectRsp(uint8_t* addr, uint8_t id, uint16_t cid, uint16_t result, uint16_t status);
bool L2CA_ConfigReq(uint16_t cid, Config* params);
bool L2CA_ConfigRsp(uint16_t cid, Config* params);
bool L2CA_DisconnectRsp(uint16_t cid);
bool L2CA_DisconnectReq(uint16_t cid);
bool BTM_SetSecurityLevel(bool outgoing, const char* name, uint8_t service, uint16_t level,
                          uint16_t psm, uint32_t proto, uint32_t channel);
void* osi_calloc_func(size_t bytes);
uint8_t L2CA_DataWrite(uint16_t cid, Header* packet);
void osi_free_func(void* ptr);
}
} // namespace esjoy_classic
