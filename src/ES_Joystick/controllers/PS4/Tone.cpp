#include "../../core/Support.h"
#if ES32LAB_HAS_JOYSTICK

#include "../../transport/Session.h"

#if ES_JOY_TONE && ES_JOY_PS4
#include "SbcEncoder.h"
#include "ToneSource.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <new>

namespace esjoy {
namespace detail {
namespace {

// All players use the same short lock for requests. Encoding, sending and
// waiting take place outside the lock. The application owns channel creation.
portMUX_TYPE requestLock = portMUX_INITIALIZER_UNLOCKED;
struct ToneLock {
    ToneLock() { portENTER_CRITICAL(&requestLock); }
    ~ToneLock() { portEXIT_CRITICAL(&requestLock); }
};

struct ToneRequest {
    uint32_t generation = 0, revision = 0;
    uint16_t hz = 0, ms = 0;
    bool active = false;
};

class Speaker;
Speaker* speakers[kSlots]{};

class Speaker {
    enum class Kind : uint8_t { Enable, Data, Disable };
    static constexpr uint8_t skipped = 3;
    const uint8_t player_;
    TaskHandle_t task_ = nullptr;
    ToneRequest request_;

    // Only the callback that claims a queued ticket can access the outgoing pair.
    static constexpr uint32_t running = UINT32_MAX;
    static constexpr uint32_t ticketMask = UINT32_MAX >> 2;
    // On the ESP32 with UDP traffic the interrupt queue took up to
    // 139 ms to drain. A later request always supersedes the old sound.
    static constexpr unsigned callbackMs = 40, maxBlockedMs = 160;
    ps4::SbcEncoder encoder_;
    ps4::ToneSource source_;
    uint8_t pair_[224];
    std::atomic<uint32_t> inFlight_{0};
    uint32_t ticket_ = 0;
    bool waiting_ = false;
    TickType_t blockedAt_ = 0;
    uint32_t generation_ = 0, revision_ = 0;
    uint16_t sequence_ = 0;
    uint8_t result_ = 0, errors_ = 0, warmup_ = 0, tail_ = 0;
    Kind kind_ = Kind::Enable;
    bool pending_ = false, enabled_ = false;
    ES_TimeInterval sentAt_;

    ToneRequest latest() const {
        ToneLock guard;
        return request_;
    }

    void finished() {
        ToneLock guard;
        if (request_.revision == revision_) request_.active = false;
    }

    static void transmit(void* context) {
        const uintptr_t tag = reinterpret_cast<uintptr_t>(context);
        const unsigned index = tag & 3u;
        if (index >= kSlots) return;
        Speaker& self = *speakers[index];
        uint32_t expected = tag >> 2;
        if (!self.inFlight_.compare_exchange_strong(expected, running)) return;
        const auto& request = self.latest();
        auto& slot = slots[self.player_ - 1];
        self.result_ = skipped;
        if (request.revision == self.revision_ && slot.generation == self.generation_) {
            self.result_ = slot.sendSpeaker(self.kind_ != Kind::Disable,
                    self.kind_ == Kind::Data ? self.pair_ : nullptr, self.sequence_);
        }
        self.inFlight_.store(0);
    }

    void send(Kind kind) {
        kind_ = kind;
        pending_ = true;
        sentAt_.resetMillis();
        if (++ticket_ > ticketMask) ticket_ = 1;
        inFlight_.store(ticket_);
        const uintptr_t tag = (uintptr_t(ticket_) << 2) | (player_ - 1);
        if (!postToBluetooth(transmit, reinterpret_cast<void*>(tag))) {
            result_ = 0;
            inFlight_.store(0);
        }
    }

    void renderPair() {
        int16_t pcm[128] = {};
        for (unsigned i = 0; i < 2; ++i) {
            if (!warmup_) source_.render(pcm);
            encoder_.encode(pcm, pair_ + 112 * i);
        }
        if (warmup_) --warmup_;
        else if (!source_.active() && !tail_) {
            tail_ = 8; // Flush the filter and drain the controller with silence.
        } else if (tail_) {
            --tail_;
        }
    }

    void resetStream() {
        enabled_ = pending_ = waiting_ = false;
        source_.stop();
        warmup_ = tail_ = errors_ = 0;
        sequence_ = 0;
    }

public:
    // The legacy scheduler has no failure return. Expire only unclaimed tickets.
    bool tick() {
        if (inFlight_.load()) {
            uint32_t queued = ticket_;
            if (sentAt_.stopwatchStopMillis() < callbackMs ||
                !inFlight_.compare_exchange_strong(queued, 0))
                return true;
            result_ = 0;
        }
        const ToneRequest next = latest();
        auto& slot = slots[player_ - 1];
        if (slot.generation != next.generation || slot.closing ||
            slot.status != Phase::CONNECTED || slot.hint != Model::PS4) {
            resetStream();
            return false;
        }
        if (generation_ != next.generation) {
            resetStream();
            generation_ = next.generation;
        }

        // Wait for the channel to drain. A write returning 2 already owns
        // its pair. Stop if the release notification never arrives.
        // The final silence can also fill the queue. Wait for space for
        // Disable even after the source ends or noTone() cancels it.
        const bool opened = pending_ && kind_ == Kind::Enable && (result_ == 1 || result_ == 2);
        const bool streamOpen = opened || (enabled_ && kind_ != Kind::Disable);
        if (slot.audioCongested.load() && (next.active || streamOpen)) {
            const auto now = xTaskGetTickCount();
            if (!waiting_) {
                blockedAt_ = now;
                waiting_ = true;
            }
            if (now - blockedAt_ < pdMS_TO_TICKS(maxBlockedMs)) return true;
            revision_ = next.revision;
            finished();
            resetStream();
            if (!streamOpen) {
                slot.releaseSpeaker(generation_);
                return false;
            }
            send(Kind::Disable);
            return true;
        }
        waiting_ = false;
        if (pending_) {
            pending_ = false;
            if (result_ == 1 || result_ == 2) {
                errors_ = 0;
                if (kind_ == Kind::Enable) {
                    enabled_ = true;
                    warmup_ = 2;
                    sequence_ = 0;
                    encoder_.reset();
                } else if (kind_ == Kind::Data) {
                    sequence_ += 2;
                    // Keep the last pair valid until the transport accepts it.
                    if (tail_ == 8) finished();
                } else {
                    enabled_ = false;
                    if (trace) trace->printf("J%u speaker off frames=%u\n", player_, sequence_);
                }
            } else if (result_ != skipped && next.revision == revision_) {
                if (++errors_ < 3) {
                    send(kind_);
                    return true;
                }
                if (trace) trace->printf("J%u speaker send failed\n", player_);
                finished();
                source_.stop();
                warmup_ = tail_ = errors_ = 0;
                if (kind_ == Kind::Disable) {
                    enabled_ = false;
                    slot.releaseSpeaker(generation_);
                }
            }
        }

        if (next.revision != revision_) {
            revision_ = next.revision;
            errors_ = tail_ = 0;
            if (next.hz) source_.start(next.hz, next.ms);
            else source_.stop();
        }
        if (!source_.active() && !tail_) {
            if (!enabled_) return false;
            send(Kind::Disable);
        } else if (!enabled_) {
            send(Kind::Enable);
        } else if (kind_ != Kind::Enable || sentAt_.stopwatchStopMillis() >= 30) {
            renderPair();
            send(Kind::Data);
        }
        return true;
    }

private:
    static void run(void* context) {
        auto& self = *static_cast<Speaker*>(context);
        const TickType_t period = pdMS_TO_TICKS(8);
        for (;;) {
            ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
            TickType_t due = xTaskGetTickCount();
            TickType_t debt = 0;
            while (self.tick()) {
                const TickType_t now = xTaskGetTickCount();
                // Poll for release only while blocked. Catch up gradually,
                // with a minimum of 4 ms between consecutive audio pairs.
                TickType_t delay = period;
                if (self.waiting_) {
                    delay = 1;
                    if (debt < pdMS_TO_TICKS(maxBlockedMs)) ++debt;
                } else if (self.kind_ != Kind::Data || !self.enabled_) {
                    debt = 0;
                } else if (debt) {
                    const TickType_t recover = debt < period / 2 ? debt : period / 2;
                    debt -= recover;
                    delay -= recover;
                }
                if (now - due >= delay) due = now;
                vTaskDelayUntil(&due, delay);
            }
        }
    }

public:
    explicit Speaker(uint8_t player) : player_(player) {}

    bool begin() {
        return xTaskCreatePinnedToCore(run, "joy-tone", 4096, this, 3, &task_, 1) == pdPASS;
    }
    void request(uint32_t generation, uint16_t hz, uint16_t ms) {
        {
            ToneLock guard;
            request_.generation = generation;
            ++request_.revision;
            request_.hz = hz;
            request_.ms = ms;
            request_.active = hz != 0;
        }
        xTaskNotifyGive(task_);
    }
    bool active(uint32_t generation) const {
        const auto state = latest();
        return state.active && state.generation == generation;
    }
};

} // namespace
} // namespace detail
} // namespace esjoy
#endif

bool ES_Joystick::tone(uint16_t hz, uint16_t ms) {
#if ES_JOY_TONE && ES_JOY_PS4
    using namespace esjoy::detail;
    if (!acceptsOutputs() || hz < 100 || hz > 4000 || !ms || ms > 2000) return false;
#if ES_JOY_MICROPHONE
    if (microphone().active) return false;
#endif
    auto*& speaker = speakers[player_ - 1];
    if (!speaker) {
        void* memory = malloc(sizeof(Speaker));
        if (!memory) return false;
        Speaker* candidate = new (memory) Speaker(player_);
        if (!candidate->begin()) {
            candidate->~Speaker();
            free(memory);
            return false;
        }
        speaker = candidate;
    }
    if (!acceptsOutputs()) return false;
    speaker->request(generation_, hz, ms);
    return true;
#else
    (void)hz;
    (void)ms;
    return false;
#endif
}

bool ES_Joystick::noTone() {
#if ES_JOY_TONE && ES_JOY_PS4
    if (!acceptsOutputs()) return false;
    auto* speaker = esjoy::detail::speakers[player_ - 1];
    if (speaker) speaker->request(generation_, 0, 0);
    return true;
#else
    return false;
#endif
}

bool ES_Joystick::toneActive() const {
#if ES_JOY_TONE && ES_JOY_PS4
    if (!acceptsOutputs()) return false;
    auto* speaker = esjoy::detail::speakers[player_ - 1];
    return speaker && speaker->active(generation_);
#else
    return false;
#endif
}

#endif // ES32LAB_HAS_JOYSTICK
