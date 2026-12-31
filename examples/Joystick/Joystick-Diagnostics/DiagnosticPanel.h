#pragma once

#include <Arduino.h>
#include <ES32Lab.h>
#include <stdio.h>
#include "DiagnosticState.h"

// Render snapshots only. | O painel apenas desenha os dados do exemplo.
class DiagnosticPanel {
    using Model = ES_Joystick::Model;
    using Mode = ES_Joystick::Mode;
    ES_TFT screen;
    TFT_eSprite frame{&screen};
    bool ready = false;

    static constexpr uint16_t bg = 0x1082, tile = 0x2945, line = 0x528A, gray = 0xBDF7,
                              white = 0xFFFF, green = 0x47E8;
#if defined(ES_JOY_TFT_RGB) && ES_JOY_TFT_RGB
    static constexpr uint16_t yellow = 0xFFC2, blue = 0x465F, orange = 0xFD23, red = 0xFB2C;
#else
    static constexpr uint16_t yellow = 0x17DF, blue = 0xFE48, orange = 0x1D3F, red = 0x633F;
#endif

    void text(int x, int y, const char* label, uint16_t color = white) {
        frame.setTextColor(color);
        frame.drawString(label, x, y, 1);
    }

#if ES_JOY_PS4 && ES_JOY_BATTERY
    // Draw in the same frame as the buttons. | Desenhe no mesmo quadro dos botões.
    void batteryHeader(const ES_Joystick& pad) {
        const auto b = pad.battery();
        text(79, 9, "PS4", blue);
        const uint16_t color = !b.available() ? gray : b.percent <= 15 ? red : green;
        frame.drawRoundRect(91, 4, 16, 10, 2, color);
        frame.fillRect(107, 7, 2, 4, color);
        if (b.available()) {
            // Round up to keep the lowest band visible. | Mostre até a menor faixa de carga.
            frame.fillRect(93, 6, (12 * b.percent + 99) / 100, 6, color);
            char value[6];
            snprintf(value, sizeof(value), "%d%%", int(b.percent));
            text(123, 9, value);
        } else {
            text(123, 9, "--", gray);
        }
        if (b.full) text(148, 9, "OK", green);
        else if (b.charging) text(148, 9, "+", yellow);
        else if (b.cableConnected) text(148, 9, "USB", blue);
    }
#endif

    void header(const ES_Joystick& pad, unsigned page) {
        const char* titles[] = {"BOTOES", "EIXOS", "TOQUE", "SAIDAS", "RESUMO", "SENSORES", "MIC"};
        const char* name = pad.model() == Model::PS4 ? "PS4" : "TCQI BLE";
        if (pad.model() == Model::MINI)
            name = pad.mode() == Mode::GAME ? "MOCUTE GAME"
                   : pad.mode() == Mode::KEY ? "MOCUTE KEY" : "MOCUTE ?";
        char number[] = {char('0' + page), 0};
        frame.fillRoundRect(2, 1, 17, 15, 3, yellow);
        text(10, 9, number, bg);
        text(43, 9, titles[page - 1]);
#if ES_JOY_PS4 && ES_JOY_BATTERY
        if (pad.model() == Model::PS4) batteryHeader(pad);
        else
#endif
            text(121, 9, name, blue);
        frame.drawFastHLine(3, 17, 154, line);
        frame.drawFastHLine(3, 114, 154, line);
        text(80, 122, pad.model() == Model::PS4 ? "OPTIONS ou Serial 1-7"
                       : pad.model() == Model::MINI ? "START ou Serial 1,2,5"
                                                    : "Telas pela Serial 1,5", gray);
    }

    void waiting(const ES_Joystick& pad) {
        text(80, 11, "DIAGNOSTICO", blue);
        frame.fillRoundRect(4, 23, 152, 22, 5, tile);
        text(80, 34, pad.status(), yellow);
        text(80, 59, "Ligue um controle", gray);
        text(80, 77, "PS4     PS ou SHARE + PS");
        text(80, 93, "MOCUTE   START, depois X");
        text(80, 109, "TCQI      Chave em ON   ");
    }

    // Yellow while held, green after release. | Amarelo ao pressionar, verde ao soltar.
    void key(int x, int y, int w, const char* label, bool active, bool seen) {
        frame.fillRoundRect(x, y - 8, w, 16, 3, active ? yellow : tile);
        if (seen && !active) frame.drawRoundRect(x, y - 8, w, 16, 3, green);
        text(x + w / 2, y, label, active ? bg : seen ? green : white);
    }

    void buttons(const DiagnosticState& s, Model model) {
        const char* arrows[] = {"CIMA", "BAIXO", "ESQ", "DIR"};
        char value[26];
        if (model == Model::TCQI) {
            for (int i = 0; i < 4; ++i) {
                const int y = 28 + 16 * i;
                key(9, y, 47, arrows[i], s.directions & (1 << i), s.seenDirections & (1 << i));
                snprintf(value, sizeof(value), "%lu", (unsigned long)s.arrows[i]);
                text(108, y, value);
            }
            snprintf(value, sizeof(value), "Ultima seta  %s",
                     s.lastDirection >= 0 && s.lastDirection < 4 ? arrows[s.lastDirection] : "-");
            text(80, 90, value, blue);
            snprintf(value, sizeof(value), "B1 Enter  %lu", (unsigned long)s.presses[0]);
            key(4, 104, 152, value, s.buttons & 1, s.seen & 1);
            return;
        }
        const char* ps[] = {"X", "O", "QUAD", "TRI", "OPT", "L1", "R1", "L2", "R2",
                            "PS", "SHARE", "L3", "R3", "TOUCH"};
        const char* mini[] = {"X", "A", "iOS", "TRI", "START"};
        const int first = model == Model::PS4 ? 29 : 42;
        for (int i = 0; i < 4; ++i)
            key(2 + 39 * i, first, 37, arrows[i], s.directions & (1 << i),
                s.seenDirections & (1 << i));
        for (int i = 0; i < (model == Model::PS4 ? 14 : 5); ++i) {
            // Keep wider labels on the last row. | Reserve a última linha para nomes longos.
            const int bit = i == 9 ? 12 : i == 10 ? 9 : i == 11 ? 10 : i == 12 ? 11 : i;
            const int x = i < 10 ? 2 + 31 * (i % 5) : 2 + 39 * (i - 10);
            const int y = model == Model::PS4 ? 50 + 19 * (i / 5) : 67;
            key(x, y, i == 4 ? 32 : i < 10 ? 29 : 37, model == Model::PS4 ? ps[i] : mini[i],
                s.buttons & (1 << bit), s.seen & (1 << bit));
        }
        text(39, 106, "ATIVO", yellow);
        text(120, 106, "JA VISTO", green);
    }

    void stick(int cx, int cy, int r, int x, int y, uint16_t color) {
        frame.fillCircle(cx, cy, r, tile);
        frame.drawCircle(cx, cy, r, line);
        frame.drawFastHLine(cx - r, cy, 2 * r + 1, line);
        frame.drawFastVLine(cx, cy - r, 2 * r + 1, line);
        const int limit = r - 3;
        int dx = x * limit / 512, dy = y * limit / 512;
        while (dx * dx + dy * dy > limit * limit) {
            const bool horizontal = dx * dx >= dy * dy;
            if (horizontal) dx += dx < 0 ? 1 : -1;
            else dy += dy < 0 ? 1 : -1;
        }
        frame.fillCircle(cx + dx, cy + dy, 3, color);
        char xy[22];
        snprintf(xy, sizeof(xy), "X%4d Y%4d", x, y);
        text(cx, cy + r + 8, xy, color);
    }

    void axes(const ES_Joystick& pad, const DiagnosticState& s) {
        const auto& input = pad.input();
        if (pad.model() != Model::PS4) {
            if (pad.model() == Model::MINI && pad.mode() == Mode::GAME) {
                stick(80, 56, 32, input.x, input.y, blue);
            } else {
                text(80, 55, "Sem analogico", yellow);
                text(80, 76, pad.model() == Model::MINI ? "Use GAME e mova a alav." : "TCQI usa pulsos");
            }
            return;
        }
        stick(40, 40, 19, input.x, input.y, blue);
        stick(120, 40, 19, input.rx, input.ry, orange);
        text(8, 40, "L", blue);
        text(151, 40, "R", orange);
        for (int i = 0; i < 2; ++i) {
            const int y = 82 + i * 20, v = i ? input.r2 : input.l2;
            const uint16_t color = i ? orange : blue;
            const char* analog = "";
#if ES_JOY_CALIBRATION
            using Feature = ES_Joystick::Feature;
            using Capability = ES_Joystick::Capability;
            const auto cap = pad.capability(i ? Feature::ANALOG_R2 : Feature::ANALOG_L2);
            analog = cap == Capability::CONFIRMED ? "ANA" : cap == Capability::UNAVAILABLE ? "N/D" : "?";
#endif
            char value[26];
            snprintf(value, sizeof(value), "%s %3d/255  max %3u  %s", i ? "R2" : "L2", v,
                     unsigned(s.peaks[i]), analog);
            text(80, y, value, color);
            frame.fillRect(8, y + 6, 144, 3, tile);
            if (v) frame.fillRect(8, y + 6, (144 * v + 254) / 255, 3, color);
        }
    }

    void touch(const ES_Joystick& pad, const DiagnosticState& s) {
#if ES_JOY_TOUCH && ES_JOY_PS4
        const auto& surface = pad.touch();
        const bool click = s.buttons & ES_Joystick::TOUCHPAD;
        frame.fillRoundRect(15, 20, 130, 65, 5, tile);
        frame.drawRoundRect(15, 20, 130, 65, 5, click ? green : line);
        if (click) frame.drawRoundRect(16, 21, 128, 63, 4, green);
        if (!surface.count()) text(80, 52, "Use 1 ou 2 dedos", gray);
        // Keep stable slots even with one finger. | Mantenha a cor do dedo que ficou.
        for (int i = 0; i < 2; ++i) {
            const auto& point = surface.point(i);
            char xy[20];
            const uint16_t color = i ? orange : blue;
            if (point.active) {
                const int x = 22 + point.x * 115 / 1919, y = 27 + point.y * 50 / 941;
                frame.fillCircle(x, y, i ? 3 : 5, color);
                snprintf(xy, sizeof(xy), "%d  X%4u  Y%3u", i + 1, unsigned(point.x), unsigned(point.y));
            } else {
                snprintf(xy, sizeof(xy), "%d  X   -  Y  -", i + 1);
            }
            text(48, 92 + 14 * i, xy, color);
        }
        char count[16];
        snprintf(count, sizeof(count), "Toques %u", surface.count());
        text(125, 92, count);
        key(96, 105, 58, "CLIQUE", click, s.seen & ES_Joystick::TOUCHPAD);
#else
        text(80, 63, "Toque desativado", gray);
#endif
    }

    void outputs(const DiagnosticState& s, bool report) {
        const char* labels[] = {"X    Cor RGB", "L1   Motor esq.", "R1   Motor dir.", "TRI  Bipe"};
        const char* colors[] = {"Padrao", "Vermelho", "Verde", "Azul"};
        for (int i = 0; i < 4; ++i) {
            const int y = report ? 65 + i * 14 : 28 + i * 16;
            const bool ask = !report && s.pending == i;
            const int result = s.outputs[i];
            if (ask) frame.fillRoundRect(2, y - 7, 156, 14, 3, yellow);
            text(51, y, labels[i], ask ? bg : white);
            text(128, y, ask ? "Funcionou?" : result > 0 ? "OK" : result < 0 ? "FALHA" : "Pendente",
                 ask ? bg : result > 0 ? green : result < 0 ? red : gray);
        }
        if (report) return;
        text(41, 92, colors[s.color & 3], blue);
        text(118, 92, "O  Parar", gray);
        text(80, 106, s.pending >= 0 ? "Cima SIM   Baixo NAO" : "Acione uma saida", yellow);
    }

    // Two center-zero graphs. Gravity appears even when the pad is still.
    // | As barras partem do centro. A gravidade aparece mesmo em repouso.
    void sensors(const ES_Joystick& pad, const DiagnosticState& s) {
        const auto& m = pad.motion();
        if (!m.available()) {
            text(80, 46, "Aguardando sensores", yellow);
            text(80, 66, "Sem dados de movimento", gray);
            text(80, 88, "Incline e gire o PS4");
            return;
        }
        for (int side = 0; side < 2; ++side) {
            const int x = 40 + side * 80;
            const uint16_t color = side ? orange : blue;
            text(x, 26, side ? "GIRO" : "ACELERACAO", color);
            char seen[4];
            s.axesSeen(seen, side * 3);
            for (int i = 0; i < 3; ++i) {
                const int y = 40 + i * 18;
                const int v = side ? m.gyro[i] : m.accel[i];
                char value[12];
                snprintf(value, sizeof(value), "%c %6d", "XYZ"[i], v);
                text(x, y, value, seen[i] == '-' ? white : green);
                frame.fillRect(x - 34, y + 6, 69, 3, tile);
                int size = v * 34 / (side ? 4096 : 8192);
                if (size > 34) size = 34;
                if (size < -34) size = -34;
                if (size > 0) frame.fillRect(x, y + 6, size, 3, color);
                if (size < 0) frame.fillRect(x + size, y + 6, -size, 3, color);
                frame.drawFastVLine(x, y + 5, 5, gray);
            }
        }
        text(80, 95, "Incline e gire nos 3 eixos", white);
        text(80, 106, "Verde = variou   X = zerar", green);
    }

    void microphone(const ES_Joystick& pad, const DiagnosticState& s) {
        const auto mic = pad.microphone();
        text(80, 28, mic.plugged && mic.headphones ? "Fone com microfone" :
             mic.headphones ? "Fone sem mic detectado" : "Conecte o fone com mic",
             mic.plugged && mic.headphones ? green : yellow);
        char value[27];
        if (mic.active) {
            snprintf(value, sizeof(value), "Nivel %3u   Pico %3u", mic.level, mic.peak);
            text(80, 45, mic.frames ? value : "Aguardando sinal", blue);
            frame.fillRoundRect(9, 55, 142, 12, 3, tile);
            const int width = mic.level * 140 / 100;
            if (width) frame.fillRect(10, 56, width, 10, blue);
            if (mic.peak) frame.drawFastVLine(10 + mic.peak * 139 / 100, 54, 14, yellow);
            snprintf(value, sizeof(value), "%u s   %s", s.seconds,
                     s.seconds > 12 || s.seconds <= 5 ? "Faca silencio" : "Fale perto do mic");
            text(80, 82, value);
            text(80, 103, "Circulo para parar", gray);
            return;
        }
        if (!s.micTried || s.micCancelled) {
            text(80, 51, s.micCancelled ? "Teste interrompido" : "Teste de 15 segundos");
            text(80, 68, "Fale e faca pausas", blue);
            text(80, 85, "Sem gravar a voz", gray);
        } else {
            snprintf(value, sizeof(value), "Minimo %u    Pico %u", s.quiet, mic.peak);
            text(80, 49, !mic.frames ? "Sem dados do microfone" :
                 s.quiet > mic.peak ? "Dados recebidos" : value, mic.frames ? blue : yellow);
            text(80, 68, s.micAnswer > 0 ? "Voz confirmada" :
                 s.micAnswer < 0 ? "Sem resposta a voz" : "Reagiu a sua voz?",
                 s.micAnswer > 0 ? green : s.micAnswer < 0 ? red : white);
            text(80, 84, "Cima SIM   Baixo NAO", gray);
        }
        text(80, 104, mic.plugged && mic.headphones ? "X para iniciar" : "Use a entrada do PS4", yellow);
    }

    void report(const DiagnosticState& s, Model model) {
        const unsigned total = model == Model::PS4 ? 14 : model == Model::MINI ? 5 : 1;
        const unsigned count = __builtin_popcount(s.seen & ((1u << total) - 1));
        const unsigned dirs = __builtin_popcount(s.seenDirections & 15u);
        char value[26];
        snprintf(value, sizeof(value), "Botoes %u/%u   Setas %u/4", count, total, dirs);
        text(80, 28, value, count == total && dirs == 4 ? green : yellow);
        if (model == Model::PS4) {
            snprintf(value, sizeof(value), "Toques %u/2   Clique %s", unsigned(s.maxTouches),
                     s.seen & ES_Joystick::TOUCHPAD ? "OK" : "-");
            text(80, 39, value, s.maxTouches == 2 && (s.seen & ES_Joystick::TOUCHPAD) ? green : gray);
            char a[4], g[4];
            s.axesSeen(a, 0);
            s.axesSeen(g, 3);
            snprintf(value, sizeof(value), "A:%s G:%s MIC:%s", a, g,
                     s.micAnswer > 0 ? "SIM" : s.micAnswer < 0 ? "NAO" : "?");
            text(80, 50, value, blue);
            frame.drawFastHLine(3, 57, 154, line);
            outputs(s, true);
        } else {
            snprintf(value, sizeof(value), "B1  %lu pulsos", (unsigned long)s.presses[0]);
            text(80, 55, value, blue);
            text(80, 84, "Toque, sensores e saidas", gray);
            text(80, 98, "somente no PS4", gray);
        }
    }

public:
    // Allocate after Bluetooth startup. | Reserve a memória depois de iniciar o Bluetooth.
    void begin() {
        pinMode(CS_SD, OUTPUT);
        digitalWrite(CS_SD, HIGH); // Share SPI safely | Libera o barramento SPI para o TFT
        screen.init();
        screen.setRotation(3);
        screen.fillScreen(bg);
        frame.setColorDepth(8);
        ready = frame.createSprite(160, 128) != nullptr;
        if (!ready) {
            screen.setTextDatum(MC_DATUM);
            screen.setTextColor(white, bg);
            screen.drawString("Sem memoria para TFT", 80, 55, 1);
            screen.drawString("Use a Serial", 80, 73, 1);
            Serial.println("Falha ao reservar memória para o painel TFT.");
            return;
        }
        frame.setTextDatum(MC_DATUM);
    }

    void draw(const ES_Joystick& pad, const DiagnosticState& s) {
        if (!ready) return;
        frame.fillSprite(bg);
        if (!pad.connected() || pad.model() == Model::AUTO) {
            waiting(pad);
        } else {
            const unsigned page = s.page >= 1 && s.page <= 7 ? s.page : 1;
            header(pad, page);
            if ((page == 3 || page == 4 || page >= 6) && pad.model() != Model::PS4) {
                text(80, 55, "Recurso do PS4", yellow);
                text(80, 75, "Escolha outra tela", gray);
            } else {
                switch (page) {
                    case 1: buttons(s, pad.model()); break;
                    case 2: axes(pad, s); break;
                    case 3: touch(pad, s); break;
                    case 4: outputs(s, false); break;
                    case 5: report(s, pad.model()); break;
                    case 6: sensors(pad, s); break;
                    case 7: microphone(pad, s); break;
                }
            }
        }
        frame.pushSprite(0, 0);
    }
};
