#pragma once
#include "TestBench.h"

struct esp_timer_create_args_t {
    void (*callback)(void*);
    void* arg;
    const char* name;
};
struct TestTimer {
    esp_timer_create_args_t args;
    uint64_t timeout;
};
using esp_timer_handle_t = TestTimer*;
namespace bench {
static TestTimer timers[4];
static unsigned timerCount;
static bool failTimerStart, failTimerCreate;
}
inline int esp_timer_create(const esp_timer_create_args_t* args, esp_timer_handle_t* handle) {
    if (bench::failTimerCreate || bench::timerCount == 4) return -1;
    *handle = &bench::timers[bench::timerCount++];
    (*handle)->args = *args;
    return ESP_OK;
}
inline int esp_timer_stop(esp_timer_handle_t t) {
    t->timeout = 0;
    return ESP_OK;
}
inline int esp_timer_start_once(esp_timer_handle_t t, uint64_t us) {
    if (bench::failTimerStart) return -1;
    t->timeout = us;
    return ESP_OK;
}
