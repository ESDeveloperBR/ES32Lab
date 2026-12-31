#pragma once
#include "LightBar.h"
#include "../../core/Config.h"
#include <ES_TimeInterval/ES_TimeInterval.h>

namespace esjoy {
namespace ps4 {

// The application, the Bluetooth task and the deadline timer share a single
// latest-value frame per player. The transport serializes access to this state.
struct Outputs {
    OutputFrame frame;
    bool dirty = false;
    bool scheduled = false;
#if ES_JOY_MICROPHONE
    bool micActive = false, micPending = false;
    uint8_t micWindow = 0, micLevel = 0, micPeak = 0;
    uint32_t micFrames = 0, micInvalid = 0;
    ES_TimeInterval micDuration, micRefresh, micSample;

    void switchMic(bool on) {
        micActive = on;
        micPending = dirty = true;
        micWindow = micLevel = 0;
        if (!on) return;
        micFrames = micInvalid = micPeak = 0;
        micDuration.resetMillis();
        micRefresh.resetMillis();
        micSample.resetMillis();
    }
#endif
#if ES_JOY_TONE
    // While streaming, each audio packet also carries the latest light and motor values.
    bool streaming = false;
#endif
#if ES_JOY_VIBRATION
    ES_TimeInterval pulse;
    uint16_t duration = 0;
    uint8_t stopRepeats = 0;

    void setMotors(uint8_t left, uint8_t right, uint16_t ms) {
        duration = (left || right) ? (ms > 2000 ? 2000 : ms) : 0;
        frame.left = duration ? left : 0;
        frame.right = duration ? right : 0;
        stopRepeats = duration ? 0 : 2;
        pulse.resetMillis();
        dirty = true;
    }

    void checkDeadline() {
        if (duration && pulse.intervalMillis(duration)) {
            setMotors(0, 0, 0);
        } else if (stopRepeats && !dirty && pulse.intervalMillis(60)) {
            --stopRepeats;
            dirty = true;
        }
    }
#endif
};

} // namespace ps4
} // namespace esjoy
