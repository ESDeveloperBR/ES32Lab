#pragma once
#include <Arduino.h>
#include <ES32Lab.h>
#include "../ES_Joystick.h"
#include <stdio.h>
#include <string.h>

// All profiles share this layout. The application keeps the count across controller changes.
class UniversalPanel {
    using Model = ES_Joystick::Model;
    using Mode = ES_Joystick::Mode;
    static constexpr uint16_t kBackground = 0x1082, kBase = 0x2945, kLine = 0x39C7, kGray = 0xBDF7,
                              kDim = 0x632C, kWhite = 0xFFFF, kGreen = 0x57F2;
#if defined(ES_JOY_TFT_RGB) && ES_JOY_TFT_RGB
    static constexpr uint16_t kYellow = 0xFFC2;
#else
    static constexpr uint16_t kYellow = 0x17DF;
#endif
    ES_TFT screen;
    struct Frame {
        Model model = Model::AUTO;
        Mode mode = Mode::UNKNOWN;
        uint8_t deviceId = 0, directions = 0, buttons = 0;
        unsigned total = 0;
        const char* status = "Iniciando..."; // status() returns static strings.
    } previous;

    void drawText(int x, int y, const char* text, uint16_t color, uint16_t background = kBackground,
                  int font = 1) {
        screen.setTextColor(color, background);
        screen.drawString(text, x, y, font);
    }

    void drawHeader(const Frame& frame, const char* name) {
        screen.fillRect(24, 0, 136, 19, kBackground);
        screen.setTextDatum(ML_DATUM);
        drawText(27, 9, frame.model == Model::AUTO ? "Universal" : name, kWhite, kBackground, 2);
        screen.setTextDatum(MC_DATUM);
        if (frame.deviceId) {
            char id[5];
            snprintf(id, sizeof(id), "#%02u", unsigned(frame.deviceId));
            drawText(148, 10, id, kGray);
        } else if (frame.model == Model::TCQI) {
            drawText(148, 10, "BLE", kGray);
        }
    }

    void drawStatus(const Frame& frame) {
        const bool connected = frame.model != Model::AUTO;
        screen.fillRect(0, 20, 160, 13, kBackground);
        screen.fillCircle(11, 26, 3, connected ? kGreen : kDim);
        screen.setTextDatum(ML_DATUM);
        drawText(26, 27, frame.status, connected ? kGreen : kGray);
        screen.setTextDatum(MC_DATUM);
        if (frame.model == Model::MINI) {
            const char* mode = frame.mode == Mode::GAME  ? "GAME"
                               : frame.mode == Mode::KEY ? "KEY"
                                                         : "?";
            drawText(144, 27, mode, kYellow);
        }
    }

    void drawArrow(int index, bool active, bool available) {
        const int dx = index == 2 ? -1 : index == 3 ? 1 : 0;
        const int dy = index == 0 ? -1 : index == 1 ? 1 : 0;
        const int x = 40 + 21 * dx, y = 69 + 21 * dy;
        screen.fillRoundRect(x - 10, y - 10, 21, 21, 5, active ? kYellow : kBase);
        screen.fillTriangle(x + 6 * dx, y + 6 * dy, x - 4 * dx + 6 * dy, y - 4 * dy - 6 * dx,
                            x - 4 * dx - 6 * dy, y - 4 * dy + 6 * dx,
                            active      ? kBackground
                            : available ? kWhite
                                        : kDim);
    }

    void drawPrimaryButton(const Frame& frame) {
        const bool active = frame.buttons & 1;
        const uint16_t bg = active ? kYellow : kBase;
        const uint16_t fg = active ? kBackground : frame.model == Model::AUTO ? kDim : kWhite;
        const char* label = frame.model == Model::AUTO   ? "-"
                            : frame.model == Model::TCQI ? "ENTER"
                                                         : "X";
        screen.fillCircle(117, 60, 22, bg);
        screen.drawCircle(117, 60, 22, active ? kWhite : kDim);
        drawText(117, 55, "B1", fg, bg, 2);
        drawText(117, 68, label, fg, bg);
    }

    void drawExtraButton(int index, const Frame& frame) {
        const bool available = frame.model == Model::MINI || frame.model == Model::PS4;
        const bool active = available && (frame.buttons & (1u << index));
        const int x = 4 + (index - 1) * 34, width = index == 4 ? 50 : 30;
        const uint16_t bg = active ? kYellow : available ? kBase : kBackground;
        const char* label = index == 1 ? "B2" : index == 2 ? "B3" : index == 3 ? "B4" : "START";
        screen.fillRoundRect(x, 106, width, 19, 4, bg);
        screen.drawRoundRect(x, 106, width, 19, 4, active ? kYellow : available ? kDim : kLine);
        drawText(x + width / 2, 116, label, active ? kBackground : available ? kWhite : kDim, bg);
    }

    void drawCounter(unsigned total) {
        char value[16];
        snprintf(value, sizeof(value), "B1 x %u", total);
        screen.fillRect(74, 86, 86, 15, kBackground);
        drawText(117, 94, strlen(value) > 14 ? value + 5 : value, kYellow);
    }

public:
    void begin() {
        // The microSD card and the TFT share SPI. Deselect the card before initializing the TFT.
        pinMode(CS_SD, OUTPUT);
        digitalWrite(CS_SD, HIGH);
        screen.init();
        screen.setRotation(3);
        screen.setTextDatum(MC_DATUM);
        screen.fillScreen(kBackground);
        previous = Frame{};
        screen.startWrite();
        screen.fillRoundRect(2, 1, 20, 17, 4, kYellow);
        drawText(12, 10, "J1", kBackground, kYellow);
        drawHeader(previous, "");
        drawStatus(previous);
        screen.fillRect(4, 34, 152, 1, kLine);
        screen.fillCircle(40, 69, 4, kLine);
        for (int i = 0; i < 4; ++i)
            drawArrow(i, false, false);
        drawPrimaryButton(previous);
        for (int i = 1; i <= 4; ++i)
            drawExtraButton(i, previous);
        drawCounter(0);
        screen.endWrite();
    }

    // Only redraw fields that changed since the last frame.
    void update(const ES_Joystick& joystick, uint8_t directions, uint16_t buttons, unsigned total) {
        Frame frame;
        frame.status = joystick.status();
        frame.total = total;
        if (joystick.connected()) {
            frame.model = joystick.model();
            frame.mode = joystick.mode();
            frame.deviceId = joystick.deviceId();
            frame.directions = directions & 15;
            frame.buttons = buttons & (frame.model == Model::TCQI ? 1 : 31);
        }
        const bool profileChanged = previous.model != frame.model;
        const bool headerChanged = profileChanged || previous.deviceId != frame.deviceId;
        const bool statusChanged = profileChanged || previous.mode != frame.mode ||
                                   strcmp(previous.status, frame.status) != 0;
        const uint8_t changedDirections = previous.directions ^ frame.directions;
        const uint8_t changedButtons = previous.buttons ^ frame.buttons;
        if (!headerChanged && !statusChanged && !changedDirections && !changedButtons &&
            previous.total == total)
            return;
        screen.startWrite();
        if (headerChanged) drawHeader(frame, joystick.name());
        if (statusChanged) drawStatus(frame);
        for (int i = 0; i < 4; ++i) {
            if (profileChanged || (changedDirections & (1u << i))) {
                drawArrow(i, frame.directions & (1u << i), frame.model != Model::AUTO);
            }
            if (profileChanged || (changedButtons & (2u << i))) drawExtraButton(i + 1, frame);
        }
        if (profileChanged || (changedButtons & 1)) drawPrimaryButton(frame);
        if (previous.total != total) drawCounter(total);
        screen.endWrite();
        previous = frame;
    }
};
