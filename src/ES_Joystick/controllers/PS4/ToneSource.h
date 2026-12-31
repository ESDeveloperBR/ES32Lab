#pragma once
#include <stdint.h>
#include <math.h>

namespace esjoy {
namespace ps4 {

// A single PCM source, independent of the SBC encoder and the Bluetooth link.
class ToneSource {
    uint32_t position_ = 0, samples_ = 0;
    float sine_ = 0, cosine_ = 1, stepSin_ = 0, stepCos_ = 1;

public:
    void start(uint16_t hz, uint16_t ms) {
        const float step = hz * (6.28318530718f / 32000.0f);
        stepSin_ = sinf(step);
        stepCos_ = cosf(step);
        sine_ = 0;
        cosine_ = 1;
        position_ = 0;
        samples_ = 32u * ms;
    }
    bool active() const { return position_ < samples_; }
    void stop() { samples_ = 0; }

    // A frame is 4 ms. Fade the first and last 2 ms to soften clicks.
    bool render(int16_t* pcm) {
        unsigned n = 0;
        for (; n < 128 && active(); ++n, ++position_) {
            uint32_t ramp = samples_ - 1 - position_;
            if (ramp > position_) ramp = position_;
            if (ramp > 64) ramp = 64;
            pcm[n] = int16_t(sine_ * (125.0f * ramp));
            const float next = sine_ * stepCos_ + cosine_ * stepSin_;
            cosine_ = cosine_ * stepCos_ - sine_ * stepSin_;
            sine_ = next;
        }
        const bool rendered = n != 0;
        while (n < 128) pcm[n++] = 0;
        return rendered;
    }
};

} // namespace ps4
} // namespace esjoy
