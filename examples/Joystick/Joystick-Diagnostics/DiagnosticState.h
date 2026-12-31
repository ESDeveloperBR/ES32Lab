#pragma once
#include <ES32Lab.h>

#if !ES_JOY_CALIBRATION || !ES_JOY_TOUCH || !ES_JOY_PS4 || !ES_JOY_MOTION || !ES_JOY_MICROPHONE
#error "Joystick-Diagnostics needs the default PS4, touch, motion, microphone and calibration features."
#endif

// One controller per session. Nothing is saved to flash.
// | Um controle por sessão. O diagnóstico não grava ajustes na flash.
struct DiagnosticState {
    uint8_t page = 1;
    uint16_t buttons = 0, seen = 0;
    uint8_t directions = 0, seenDirections = 0;
    uint32_t arrows[4]{}, presses[14]{};
    int lastDirection = -1;
    uint8_t peaks[2]{}, maxTouches = 0, contacts = 0;
    int8_t outputs[4]{}; // RGB, L1, R1, beep. 0 pending, +1 yes, -1 no | 0 pendente, +1 sim, -1 não
    int pending = -1;
    uint8_t color = 0;
    ES_Joystick::Mode mode = ES_Joystick::Mode::UNKNOWN;
    int16_t minimum[4]{}, maximum[4]{};
    uint8_t axes = 0;
    // Relative movement, never a factory calibration. | Variação bruta, sem calibrar o controle.
    bool requested = false, haveMotion = false;
    int16_t low[6]{}, high[6]{};
    bool micRunning = false, micTried = false, micCancelled = false;
    int8_t micAnswer = 0;
    uint8_t seconds = 0, quiet = 100;
    ES_TimeInterval sessionTime, micTime;

    void resetMotion() { haveMotion = false; }

    void trackMotion(const ES_Joystick::Motion& m) {
        if (!m.available()) return;
        for (unsigned i = 0; i < 6; ++i) {
            const int16_t v = i < 3 ? m.accel[i] : m.gyro[i - 3];
            if (!haveMotion || v < low[i]) low[i] = v;
            if (!haveMotion || v > high[i]) high[i] = v;
        }
        haveMotion = true;
    }

    // Show which axes changed noticeably. | Indício visual, não é um laudo de precisão.
    void axesSeen(char* label, unsigned offset) const {
        for (unsigned i = 0; i < 3; ++i) {
            const unsigned k = offset + i;
            label[i] = haveMotion && int(high[k]) - low[k] >= 1024 ? "XYZ"[i] : '-';
        }
        label[3] = 0;
    }

    // Undo the B1..B4 permutation for labels printed on the shell.
    // | Desfaz o remapeamento de B1 a B4 para mostrar os símbolos da carcaça.
    static uint16_t physicalButtons(const ES_Joystick& pad) {
        const uint16_t logical = pad.input().buttons;
        uint16_t result = logical & 0xFFF0;
        for (unsigned i = 0; i < 4; ++i) {
            const unsigned destination = pad.calibration().face[i];
            if (logical & (1u << (destination - 1))) result |= 1u << i;
        }
        return result;
    }

    void record(const ES_Joystick& pad) {
        const auto& input = pad.input();
        const auto& raw = pad.rawAxes();
        mode = pad.mode();
        const uint16_t next = physicalButtons(pad);
        // Do not count left-stick motion as a PS4 D-pad test.
        // | No PS4, não conte o analógico esquerdo como teste das setas.
        const uint8_t d = pad.model() == ES_Joystick::Model::PS4 && raw.hat >= 8
                              ? 0 : input.directions;
        for (int i = 0; i < 4; ++i) {
            if ((d & ~directions) & (1u << i)) {
                ++arrows[i];
                lastDirection = i;
            }
        }
        for (int i = 0; i < 14; ++i)
            if ((next & ~buttons) & (1u << i)) ++presses[i];
        buttons = next;
        directions = d;
        seen |= buttons;
        seenDirections |= directions;

        const int16_t values[] = {input.x, input.y, input.rx, input.ry};
        for (unsigned i = 0; i < raw.count; ++i) {
            if (i >= axes || values[i] < minimum[i]) minimum[i] = values[i];
            if (i >= axes || values[i] > maximum[i]) maximum[i] = values[i];
        }
        if (raw.count > axes) axes = raw.count;
        if (input.l2 > peaks[0]) peaks[0] = input.l2;
        if (input.r2 > peaks[1]) peaks[1] = input.r2;
        // Slot 1 may remain alone. Always check both.
        // | O segundo dedo pode ficar sozinho. Consulte as duas posições.
        const auto& t = pad.touch();
        contacts = (t.point(0).active ? 1 : 0) | (t.point(1).active ? 2 : 0);
        if (t.count() > maxTouches) maxTouches = t.count();
        if (pad.model() == ES_Joystick::Model::PS4) trackMotion(pad.motion());
    }
};
