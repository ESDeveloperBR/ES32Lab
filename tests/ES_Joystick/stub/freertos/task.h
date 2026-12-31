#pragma once
#include "../TestBench.h"
constexpr int pdPASS = 1;
inline int xTaskCreate(void (*func)(void*), const char*, int, void* arg, int, void*) {
    func(arg);
    return pdPASS;
}
inline void vTaskDelete(void*) {}

#ifdef TEST_PS4_TONE
using TaskHandle_t = void*;
using TickType_t = uint32_t;
constexpr uint32_t portMAX_DELAY = 0xFFFFFFFF;
namespace bench {
static int taskCount;
static bool failTask;
}
inline int xTaskCreatePinnedToCore(void (*)(void*), const char*, int, void* arg, int,
                                   TaskHandle_t* task, int) {
    if (bench::failTask) return 0;
    *task = arg;
    ++bench::taskCount;
    return pdPASS;
}
inline void xTaskNotifyGive(TaskHandle_t) {}
inline void ulTaskNotifyTake(int, uint32_t) {}
inline TickType_t pdMS_TO_TICKS(uint32_t ms) { return ms; }
inline TickType_t xTaskGetTickCount() { return bench::nowMs; }
inline void vTaskDelayUntil(TickType_t*, TickType_t) { assert(false); }
#endif
