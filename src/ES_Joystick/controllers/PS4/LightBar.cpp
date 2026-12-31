#include "../../core/Support.h"
#if ES32LAB_HAS_JOYSTICK

#include "../../transport/Session.h"

#if ES_JOY_PS4_OUTPUTS
#if ES_JOY_MICROPHONE
#include "Microphone.h"
#endif
#if ES_JOY_TONE || ES_JOY_MICROPHONE
#include "SpeakerReport.h"
#endif
#if ES_JOY_VIBRATION
#include <esp_timer.h>
#endif

namespace esjoy {
namespace detail {
namespace {

// Only protect the frame. No allocation, stack callbacks or I/O under this lock.
portMUX_TYPE outputLock = portMUX_INITIALIZER_UNLOCKED;
struct OutputLock {
    OutputLock() { portENTER_CRITICAL(&outputLock); }
    ~OutputLock() { portEXIT_CRITICAL(&outputLock); }
};

bool validPS4(const Session& slot, uint32_t generation) {
    return slot.generation == generation && !slot.closing && slot.status == Phase::CONNECTED &&
           slot.hint == Model::PS4;
}

// Called on the Bluetooth task. The callback carries a session token, never
// a copy of the frame: a newer stop or color replaces a waiting command.
void transmitOutput(void* token, bool disconnecting) {
    Session* slot = sessionFromToken(token);
    if (!slot) return;
    auto& out = slot->outputs;
    ps4::OutputFrame frame;
#if ES_JOY_MICROPHONE
    bool configureMic = false, enableMic = false;
#endif
    {
        OutputLock guard;
        out.scheduled = false;
#if ES_JOY_TONE
        if (out.streaming) return; // The next SBC packet consumes the latest state.
#endif
#if ES_JOY_MICROPHONE
        if (disconnecting && out.micActive) out.switchMic(false);
        configureMic = out.micActive || out.micPending;
        enableMic = out.micActive;
#endif
#if ES_JOY_VIBRATION
        if (disconnecting) {
            if (!out.duration && !out.stopRepeats
#if ES_JOY_MICROPHONE
                && !configureMic
#endif
            ) return;
            out.setMotors(0, 0, 0);
        } else {
            out.checkDeadline();
        }
#else
        (void)disconnecting;
#endif
        if (!out.dirty || !slot->rgbAllowed || slot->closing || slot->status != Phase::CONNECTED ||
            slot->hint != Model::PS4)
            return;
        frame = out.frame;
#if ES_JOY_MICROPHONE
        if (configureMic) frame.format = 0;
        out.micPending = false;
#endif
        out.dirty = false;
    }
    const auto cid = frame.format == 2 ? slot->control.cid : slot->data.cid;
    if (!cid) return;
    constexpr size_t headroom = 24, length = 79;
    auto* h = static_cast<Header*>(osi_calloc_func(sizeof(Header) + headroom + length));
    uint8_t result = 0;
    if (h) {
        h->offset = headroom;
        auto* p = reinterpret_cast<uint8_t*>(h + 1) + headroom;
#if ES_JOY_MICROPHONE
        if (configureMic) {
            h->length = ps4::buildSpeakerReport(frame, false, nullptr, 0, p, length);
            if (enableMic) {
                p[3] = 0xA1;
                p[24] = 0x40;
                ps4::finishReport(p, length);
            }
        } else
#endif
            h->length = ps4::buildOutputReport(frame, p, length);
        // L2CAP owns the buffer. A nonzero result includes accepted but congested.
        result = L2CA_DataWrite(cid, h);
    }
    if (!result) {
        // Retry the latest state, never a cached vibration that could have expired.
        OutputLock guard;
        out.dirty = true;
#if ES_JOY_MICROPHONE
        if (configureMic) out.micPending = true;
#endif
    }
    if (trace)
        trace->printf("J%u RGB=%u,%u,%u E=%u D=%u cid=%u tx=%u tipo=%u\n", slot->player,
                      frame.color.r, frame.color.g, frame.color.b, frame.left, frame.right, cid,
                      result, frame.format);
}

void sendOutput(void* token) {
    transmitOutput(token, false);
}

// Leave dirty set for the next poll if the BTU queue was full.
bool postOutput(Session& slot, uint32_t generation) {
    if (postToBluetooth(sendOutput, makeToken(slot.player, generation))) return true;
    OutputLock guard;
    if (slot.generation == generation) slot.outputs.scheduled = false;
    return false;
}

// Called with the frame locked. At most one outstanding callback per player.
bool schedule(ps4::Outputs& out) {
#if ES_JOY_TONE
    if (out.streaming) return false;
#endif
    if (!out.dirty || out.scheduled) return false;
    out.scheduled = true;
    return true;
}

#if ES_JOY_VIBRATION
// One lazy, reusable one-shot timer per vibrating slot. The timer service never
// writes Bluetooth packets. It only posts a stop if this pulse is still due.
esp_timer_handle_t deadlines[kSlots]{};
void onDeadline(void* context) {
    auto& slot = *static_cast<Session*>(context);
    const uint32_t generation = slot.generation.load();
    {
        OutputLock guard;
        auto& out = slot.outputs;
        if (!validPS4(slot, generation) || !out.duration) return;
        out.checkDeadline();
        if (out.duration || !schedule(out)) return;
    }
    postOutput(slot, generation);
}

bool prepareTimer(Session& slot) {
    auto& timer = deadlines[slot.player - 1];
    if (timer) return true;
    esp_timer_create_args_t args{};
    args.callback = onDeadline;
    args.arg = &slot;
    args.name = "joy-stop";
    return esp_timer_create(&args, &timer) == ESP_OK;
}
#endif
} // namespace

void Session::clearOutputs() {
    OutputLock guard;
    outputs = ps4::Outputs{};
}

#if ES_JOY_MICROPHONE
bool Session::receiveAudio(const uint8_t* hid, size_t length) {
    // Inspect on the Bluetooth task. Do not copy or store the voice data.
    const bool valid = ps4::MicrophoneMeter::validPacket(hid, length);
    {
        OutputLock guard;
        if (!outputs.micActive) return valid;
    }
    uint8_t level = 0;
    const unsigned count = valid ? ps4::MicrophoneMeter::measure(hid + 1, length - 1, level) : 0;
    OutputLock guard;
    if (outputs.micActive) {
        if (!count) ++outputs.micInvalid;
        outputs.micFrames += count;
        if (level > outputs.micWindow) outputs.micWindow = level;
        if (level > outputs.micPeak) outputs.micPeak = level;
    }
    return valid;
}
#endif

#if ES_JOY_TONE
// A callback can fail to run even for the final disable. Unblock other
// outputs only if this is still the same player session.
void Session::releaseSpeaker(uint32_t expectedGeneration) {
    OutputLock guard;
    if (validPS4(*this, expectedGeneration) && outputs.streaming) {
        outputs.streaming = false;
        outputs.dirty = true;
    }
}

// On the Bluetooth task only. The audio worker never reads L2CAP channel IDs.
// Snapshot at send time so a queued frame cannot restart an expired motor.
uint8_t Session::sendSpeaker(bool enable, const uint8_t* frames, uint16_t sequence, bool final) {
    if (!rgbAllowed || !data.cid || closing || status != Phase::CONNECTED || hint != Model::PS4)
        return 0;
    ps4::OutputFrame frame;
    {
        OutputLock guard;
#if ES_JOY_VIBRATION
        outputs.checkDeadline();
#endif
        frame = outputs.frame;
        if (final) frame.left = frame.right = 0;
        outputs.dirty = false;
        outputs.streaming = enable;
    }

    constexpr size_t headroom = 24;
    const size_t size = frames ? 335 : 79;
    auto* h = static_cast<Header*>(osi_calloc_func(sizeof(Header) + headroom + size));
    uint8_t result = 0;
    if (h) {
        h->offset = headroom;
        auto* p = reinterpret_cast<uint8_t*>(h + 1) + headroom;
        h->length = ps4::buildSpeakerReport(frame, enable, frames, sequence, p, size);
        result = L2CA_DataWrite(data.cid, h);
    }
    if (!result) {
        OutputLock guard;
        outputs.streaming = false;
        outputs.dirty = true;
    }
    return result;
}
#endif

#if ES_JOY_VIBRATION || ES_JOY_TONE || ES_JOY_MICROPHONE
void Session::stopBeforeClose() {
    // A requested disconnect is the last chance to zero the motors on this link.
#if ES_JOY_TONE
    bool mute;
    {
        OutputLock guard;
        mute = outputs.streaming;
#if ES_JOY_VIBRATION
        if (mute) outputs.setMotors(0, 0, 0);
#endif
    }
    if (mute) {
        sendSpeaker(false, nullptr, 0, true);
        return;
    }
#endif
#if ES_JOY_VIBRATION || ES_JOY_MICROPHONE
    transmitOutput(makeToken(player, generation.load()), true);
#endif
}
#endif

} // namespace detail
} // namespace esjoy

using namespace esjoy::detail;

bool ES_Joystick::acceptsOutputs() const {
    return player_ && connected() && model() == Model::PS4 &&
           validPS4(slots[player_ - 1], generation_);
}

#if ES_JOY_MICROPHONE
void ES_Joystick::updateJack(const uint8_t* report, size_t length) {
    const uint8_t next = length == 78 ? report[32] & 0x60 : 0;
    if (next != jackCandidate_) {
        jackCandidate_ = next;
        jackTimer_.resetMillis();
    } else if (next != jack_ && jackTimer_.intervalMillis(40)) {
        jack_ = next;
        if (jack_ != 0x60) stopMicrophoneTest();
    }
}

ES_Joystick::MicrophoneStatus ES_Joystick::microphone() const {
    MicrophoneStatus status;
    OutputLock guard;
    if (!acceptsOutputs()) return status;
    const auto& out = slots[player_ - 1].outputs;
    status.headphones = jack_ & 0x20;
    status.plugged = jack_ & 0x40;
    status.active = out.micActive;
    status.level = out.micLevel;
    status.peak = out.micPeak;
    status.frames = out.micFrames;
    status.invalid = out.micInvalid;
    return status;
}

bool ES_Joystick::setMicrophoneTest(bool enabled) {
    OutputLock guard;
    if (!acceptsOutputs()) return false;
    auto& out = slots[player_ - 1].outputs;
    if (enabled == out.micActive || (enabled && jack_ != 0x60)) return false;
#if ES_JOY_TONE
    if (enabled && out.streaming) return false;
#endif
    out.switchMic(enabled);
    return true;
}
#endif

#if ES_JOY_RGB
void ES_Joystick::scheduleRGB() {
    format_ = 0;
    target_ = playerColor();
    sends_ = 2;
    rgbDelay_ = 150;
    rgbTimer_.resetMillis();
}
#endif

void ES_Joystick::processOutputs() {
    auto& slot = slots[player_ - 1];
    {
        OutputLock guard;
        if (!validPS4(slot, generation_)) return;
        auto& out = slot.outputs;
#if ES_JOY_MICROPHONE
        if (out.micActive) {
            if (out.micSample.intervalMillis(125)) {
                out.micLevel = out.micWindow;
                out.micWindow = 0;
            }
            if (out.micDuration.intervalMillis(15000)) out.switchMic(false);
            else if (out.micRefresh.intervalMillis(450)) out.dirty = true;
        }
#endif
#if ES_JOY_RGB
        if (sends_ && (!rgbDelay_ || rgbTimer_.intervalMillis(rgbDelay_))) {
            out.frame.light = true;
            out.frame.color = target_;
            out.frame.format = format_;
            out.dirty = true;
            --sends_;
            // Repeat automatic colors once after the pad's startup animation.
            rgbDelay_ = 850;
            rgbTimer_.resetMillis();
        }
#endif
#if ES_JOY_VIBRATION
        out.checkDeadline();
#endif
        if (!schedule(out)) return;
    }
    postOutput(slot, generation_);
}
#endif

void ES_Joystick::autoRGB(bool enabled) {
#if ES_JOY_RGB && ES_JOY_PS4
    automatic_ = enabled;
    sends_ = 0;
    if (enabled) {
        if (acceptsOutputs()) scheduleRGB();
    } else {
        // Cancel pending color changes without cancelling a motor command.
        OutputLock guard;
        if (!acceptsOutputs()) return;
        auto& out = slots[player_ - 1].outputs;
        out.frame.light = false;
        out.frame.color = {};
        out.frame.format = 0;
#if ES_JOY_VIBRATION
        if (!out.duration && !out.stopRepeats)
#endif
#if ES_JOY_MICROPHONE
        if (!out.micPending && !out.micActive)
#endif
            out.dirty = false;
    }
#else
    (void)enabled;
#endif
}

bool ES_Joystick::vibrate(uint8_t left, uint8_t right, uint16_t durationMs) {
#if ES_JOY_PS4 && ES_JOY_VIBRATION
    if (!acceptsOutputs()) return false;
    auto& slot = slots[player_ - 1];
    const bool start = durationMs && (left || right);
    if (start && !prepareTimer(slot)) return false;
    auto timer = deadlines[player_ - 1];
    if (timer) esp_timer_stop(timer);
    bool stopNow = false;
    {
        OutputLock guard;
        if (!validPS4(slot, generation_)) return false;
        slot.outputs.setMotors(left, right, durationMs);
        durationMs = slot.outputs.duration;
        if (!start) stopNow = schedule(slot.outputs);
    }
    // A stop must not depend on the next application frame.
    if (stopNow && !postOutput(slot, generation_)) return false;
    if (start && esp_timer_start_once(timer, (durationMs + 1u) * 1000u) != ESP_OK) {
        stopVibration();
        return false;
    }
    return true;
#else
    (void)left;
    (void)right;
    (void)durationMs;
    return false;
#endif
}

bool ES_Joystick::stopVibration() {
    return vibrate(0, 0, 0);
}

uint8_t ES_Joystick::leftMotor() const {
#if ES_JOY_PS4 && ES_JOY_VIBRATION
    OutputLock guard;
    if (acceptsOutputs()) return slots[player_ - 1].outputs.frame.left;
#endif
    return 0;
}

uint8_t ES_Joystick::rightMotor() const {
#if ES_JOY_PS4 && ES_JOY_VIBRATION
    OutputLock guard;
    if (acceptsOutputs()) return slots[player_ - 1].outputs.frame.right;
#endif
    return 0;
}

#endif // ES32LAB_HAS_JOYSTICK
