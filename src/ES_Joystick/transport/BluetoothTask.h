#pragma once
#include <esp_idf_version.h>
#include <stdint.h>

// L2CAP operations must run on Bluedroid's BTU task alongside its callbacks.
// Never execute a rejected request on the caller's task (loop, timer or audio).
namespace esjoy_classic {
using Action = void (*)(void*);

#if ESP_IDF_VERSION_MAJOR == 4
extern "C" void bta_dmexecutecallback(Action action, void* context);
inline bool postToBluetooth(Action action, void* context) {
    bta_dmexecutecallback(action, context);
    return true; // The legacy scheduler does not report enqueue failures.
}
#else
// ESP-IDF 5.x: btu_init.c and osi/thread.h. Queue zero is the BTU work queue.
struct osi_thread;
extern "C" osi_thread* btu_get_current_thread();
extern "C" bool osi_thread_post(osi_thread*, Action, void*, int queue, uint32_t timeout);
inline bool postToBluetooth(Action action, void* context) {
    auto* thread = btu_get_current_thread();
    return thread && osi_thread_post(thread, action, context, 0, 0);
}
#endif
} // namespace esjoy_classic
