#pragma once
#include "../core/Config.h"
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <atomic>

namespace esjoy {
namespace detail {

inline void recordPeak(std::atomic<unsigned>& peak, unsigned count) {
    unsigned old = peak.load(std::memory_order_relaxed);
    while (old < count && !peak.compare_exchange_weak(old, count, std::memory_order_relaxed)) {}
}

// One producer per transport queue. Preserve the existing drop-oldest policy.
// Sample on enqueue so that a burst is visible even after the consumer drains it.
template <class Packet>
void enqueueReport(QueueHandle_t queue, const Packet& packet, std::atomic<unsigned>& peak,
                   std::atomic<uint32_t>& drops) {
    if (xQueueSend(queue, &packet, 0) != pdTRUE) {
        recordPeak(peak, kReportCapacity);
        Packet discarded;
        if (xQueueReceive(queue, &discarded, 0) == pdTRUE) ++drops;
        if (xQueueSend(queue, &packet, 0) != pdTRUE) ++drops;
    } else if (peak.load(std::memory_order_relaxed) < kReportCapacity) {
        const unsigned count = uxQueueMessagesWaiting(queue);
        recordPeak(peak, count ? count : 1);
    }
}

} // namespace detail
} // namespace esjoy
