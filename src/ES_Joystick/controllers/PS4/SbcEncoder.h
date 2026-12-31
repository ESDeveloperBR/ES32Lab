#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace esjoy {
namespace ps4 {

// Fixed SBC profile from the ES32Lab audio tests and Santa Rescue 3D.
// Bluetooth SIG, A2DP v1.4.1, Appendix B, Tables 8.22 and 8.24.
// Stereo, 32 kHz, 16 blocks, 8 subbands, loudness, shared bitpool of 50.
// Both channels carry the same samples, so the analysis filter runs just once.
class SbcEncoder {
    float history_[80] = {};
    float bands_[16][8];

    void analyze(const int16_t* pcm, float* output) {
        static const float window[80] = {
            0.00000000E+00f, 1.56575398E-04f, 3.43256425E-04f, 5.54620202E-04f,
            8.23919506E-04f, 1.13992507E-03f, 1.47640169E-03f, 1.78371725E-03f,
            2.01182542E-03f, 2.10371989E-03f, 1.99454554E-03f, 1.61656283E-03f,
            9.02154502E-04f, -1.78805361E-04f, -1.64973098E-03f, -3.49717454E-03f,
            5.65949473E-03f, 8.02941163E-03f, 1.04584443E-02f, 1.27472335E-02f,
            1.46525263E-02f, 1.59045603E-02f, 1.62208471E-02f, 1.53184106E-02f,
            1.29371806E-02f, 8.85757540E-03f, 2.92408442E-03f, -4.91578024E-03f,
            -1.46404076E-02f, -2.61098752E-02f, -3.90751381E-02f, -5.31873032E-02f,
            6.79989431E-02f, 8.29847578E-02f, 9.75753918E-02f, 1.11196689E-01f,
            1.23264548E-01f, 1.33264415E-01f, 1.40753505E-01f, 1.45389847E-01f,
            1.46955068E-01f, 1.45389847E-01f, 1.40753505E-01f, 1.33264415E-01f,
            1.23264548E-01f, 1.11196689E-01f, 9.75753918E-02f, 8.29847578E-02f,
            -6.79989431E-02f, -5.31873032E-02f, -3.90751381E-02f, -2.61098752E-02f,
            -1.46404076E-02f, -4.91578024E-03f, 2.92408442E-03f, 8.85757540E-03f,
            1.29371806E-02f, 1.53184106E-02f, 1.62208471E-02f, 1.59045603E-02f,
            1.46525263E-02f, 1.27472335E-02f, 1.04584443E-02f, 8.02941163E-03f,
            -5.65949473E-03f, -3.49717454E-03f, -1.64973098E-03f, -1.78805361E-04f,
            9.02154502E-04f, 1.61656283E-03f, 1.99454554E-03f, 2.10371989E-03f,
            2.01182542E-03f, 1.78371725E-03f, 1.47640169E-03f, 1.13992507E-03f,
            8.23919506E-04f, 5.54620202E-04f, 3.43256425E-04f, 1.56575398E-04f
        };
        // cos((band + 0.5) * j * pi / 8), 0 <= j < 8.
        static const float cosine[8][8] = {
            {1.000000000f, 0.980785280f, 0.923879533f, 0.831469612f,
             0.707106781f, 0.555570233f, 0.382683432f, 0.195090322f},
            {1.000000000f, 0.831469612f, 0.382683432f, -0.195090322f,
             -0.707106781f, -0.980785280f, -0.923879533f, -0.555570233f},
            {1.000000000f, 0.555570233f, -0.382683432f, -0.980785280f,
             -0.707106781f, 0.195090322f, 0.923879533f, 0.831469612f},
            {1.000000000f, 0.195090322f, -0.923879533f, -0.555570233f,
             0.707106781f, 0.831469612f, -0.382683432f, -0.980785280f},
            {1.000000000f, -0.195090322f, -0.923879533f, 0.555570233f,
             0.707106781f, -0.831469612f, -0.382683432f, 0.980785280f},
            {1.000000000f, -0.555570233f, -0.382683432f, 0.980785280f,
             -0.707106781f, -0.195090322f, 0.923879533f, -0.831469612f},
            {1.000000000f, -0.831469612f, 0.382683432f, 0.195090322f,
             -0.707106781f, 0.980785280f, -0.923879533f, 0.555570233f},
            {1.000000000f, -0.980785280f, 0.923879533f, -0.831469612f,
             0.707106781f, -0.555570233f, 0.382683432f, -0.195090322f}
        };
        float* x = history_;
        memmove(x + 8, x, 72 * sizeof(float));
        for (int n = 0; n < 8; ++n) x[7 - n] = float(pcm[n]);
        float sum[16];
        for (int j = 0; j < 16; ++j) {
            sum[j] = x[j] * window[j] + x[j + 16] * window[j + 16] +
                     x[j + 32] * window[j + 32] + x[j + 48] * window[j + 48] +
                     x[j + 64] * window[j + 64];
        }
        // Fold the 16 columns into eight using cosine symmetry.
        const float v[8] = {sum[4],          sum[3] + sum[5],   sum[2] + sum[6],
                            sum[1] + sum[7], sum[0] + sum[8],   sum[9] - sum[15],
                            sum[10] - sum[14], sum[11] - sum[13]};
        for (int b = 0; b < 8; ++b) {
            float value = v[0];
            for (int k = 1; k < 8; ++k) value += cosine[b][k] * v[k];
            output[b] = value;
        }
    }

    static int width(int value) {
        return value < 2 ? 0 : (value > 16 ? 16 : value);
    }

    // The initial bit needs are identical. Distribute remaining bits in L/R
    // pairs for each subband, then serialize the left channel before the right.
    static void allocateBits(const uint8_t* scale, uint8_t* bits) {
        static const int8_t offset[8] = {-3, 0, 0, 0, 0, 0, 1, 2};
        int need[8];
        int threshold = 0;
        for (int j = 0; j < 8; ++j) {
            const int d = int(scale[j]) - offset[j];
            need[j] = scale[j] ? (d > 0 ? d / 2 : d) : -5;
            if (need[j] > threshold) threshold = need[j];
        }
        for (;;) {
            int total = 0;
            for (int j = 0; j < 8; ++j) total += 2 * width(need[j] - threshold + 1);
            if (total > 50) break;
            --threshold;
        }
        int remaining = 50;
        for (int j = 0; j < 8; ++j) {
            bits[j] = bits[j + 8] = uint8_t(width(need[j] - threshold));
            remaining -= 2 * bits[j];
        }
        for (int k = 0; k < 16 && remaining; ++k) {
            const int j = (k >> 1) + 8 * (k & 1);
            const int extra = width(need[k >> 1] - threshold + 1) - bits[j];
            if (extra <= remaining) {
                bits[j] += extra;
                remaining -= extra;
            }
        }
        for (int k = 0; k < 16 && remaining; ++k) {
            const int j = (k >> 1) + 8 * (k & 1);
            if (bits[j] < 16) {
                ++bits[j];
                --remaining;
            }
        }
    }

    static uint8_t headerCrc(const uint8_t* frame) {
        uint8_t reg = 0x0F;
        for (int i = 1; i < 12; ++i) {
            if (i == 3) continue;
            reg ^= frame[i];
            for (int k = 0; k < 8; ++k)
                reg = uint8_t((reg << 1) ^ ((reg & 128) ? 0x1D : 0));
        }
        return reg;
    }

public:
    // Reset only at a stream boundary. Adjacent frames share filter history.
    void reset() { memset(history_, 0, sizeof(history_)); }

    // One 4 ms frame. Use a separate encoder per independent stream.
    void encode(const int16_t* mono128, uint8_t* dst112) {
        uint8_t scale[8] = {}, bits[16];
        float peak[8] = {};
        for (int n = 0; n < 16; ++n) {
            analyze(mono128 + 8 * n, bands_[n]);
            for (int j = 0; j < 8; ++j) {
                const float magnitude = fabsf(bands_[n][j]);
                if (magnitude > peak[j]) peak[j] = magnitude;
            }
        }
        dst112[0] = 0x9C;
        dst112[1] = 0x79;
        dst112[2] = 50;
        for (int j = 0; j < 8; ++j) {
            while (scale[j] < 15 && peak[j] >= float(2u << scale[j])) ++scale[j];
            if (j & 1) {
                const uint8_t pair = uint8_t((scale[j - 1] << 4) | scale[j]);
                dst112[4 + (j >> 1)] = dst112[8 + (j >> 1)] = pair;
            }
        }
        dst112[3] = headerCrc(dst112);
        allocateBits(scale, bits);

        float gain[16];
        for (int j = 0; j < 16; ++j)
            gain[j] = float((1u << bits[j]) - 1) / float(4u << scale[j & 7]);

        uint8_t* out = dst112 + 12;
        uint32_t buffer = 0;
        unsigned used = 0;
        for (int n = 0; n < 16; ++n) {
            for (int j = 0; j < 16; ++j) {
                if (!bits[j]) continue;
                const int band = j & 7;
                const float value = (bands_[n][band] + float(2u << scale[band])) * gain[j];
                const uint32_t limit = (1u << bits[j]) - 1;
                uint32_t index = value <= 0 ? 0u : uint32_t(value);
                if (index >= limit) index = limit - 1;
                buffer = (buffer << bits[j]) | index;
                used += bits[j];
                while (used >= 8) {
                    used -= 8;
                    *out++ = uint8_t(buffer >> used);
                }
            }
        }
    }
};

} // namespace ps4
} // namespace esjoy
