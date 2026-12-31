#pragma once
#include <Arduino.h>
#include <ES32Lab.h>

// Show the active controller and the selected target first.
// | Mostre primeiro o controle ativo e o alvo selecionado.
class PairingPanel {
    using J = ES_Joystick;
    ES_TFT screen;
    ES_TimeInterval refresh;
    static constexpr uint16_t bg = 0x1082, white = 0xFFFF, green = 0x57F2, gray = 0xCE59;
#if defined(ES_JOY_TFT_RGB) && ES_JOY_TFT_RGB
    static constexpr uint16_t yellow = 0xFFC2, red = 0xFAAA;
#else
    static constexpr uint16_t yellow = 0x17DF, red = 0x52BF;
#endif
    struct Row {
        uint8_t id = 0;
        J::Model model = J::Model::AUTO;
        bool blocked = false, active = false, selected = false;
    } previous[3];
    unsigned presses = 0, shown = ~0u;
    char notice[26] = "Comandos pelo serial";
    uint16_t ink = gray;
    bool changed = true;
    const char* lastStatus = nullptr;
    uint8_t lastId = 255;

    void label(int x, int y, const char* text, uint16_t color, int font = 1) {
        screen.setTextColor(color, bg);
        screen.drawString(text, x, y, font);
    }
    void row(unsigned i, const Row& r) {
        Row& old = previous[i];
        if (old.id == r.id && old.model == r.model && old.blocked == r.blocked &&
            old.active == r.active && old.selected == r.selected) return;
        old = r;
        const int y = 48 + 19 * i;
        screen.fillRect(0, y, 160, 18, bg);
        if (!r.id) return;
        char id[6];
        snprintf(id, sizeof(id), "%c#%02u", r.selected ? '>' : ' ', r.id);
        label(2, y + 9, id, r.selected ? yellow : gray);
        label(31, y + 9, r.model == J::Model::PS4 ? "PS4" :
              r.model == J::Model::TCQI ? "TCQI" : "MOCUTE", white, 2);
        screen.setTextDatum(MR_DATUM);
        label(156, y + 9, r.blocked ? "BLOQUEADO" : r.active ? "CONECTADO" : "LIBERADO",
              r.blocked ? red : r.active ? green : gray);
        screen.setTextDatum(ML_DATUM);
    }

public:
    void begin() {
        pinMode(CS_SD, OUTPUT);
        digitalWrite(CS_SD, HIGH);
        screen.init();
        screen.setRotation(3);
        screen.fillScreen(bg);
        screen.setTextDatum(ML_DATUM);
        label(5, 10, "Pareamentos", white, 2);
        screen.fillRect(4, 21, 152, 1, 0x4208);
        screen.fillRect(4, 45, 152, 1, 0x4208);
        screen.fillRect(4, 107, 152, 1, 0x4208);
        label(18, 33, "Iniciando...", yellow, 2);
    }
    void countPress() { ++presses; }
    void message(const char* text, uint8_t id = 0, bool warning = false) {
        if (id) snprintf(notice, sizeof(notice), "#%02u %s", id, text);
        else snprintf(notice, sizeof(notice), "%s", text);
        ink = warning ? yellow : white;
        changed = true;
    }
    void result(char command, uint8_t id, bool success) {
        if (!success) return message("Falha na operacao", id, true);
        message(command == 'B' ? "Bloqueado" : command == 'U' ? "Liberado" :
                command == 'F' ? "Esquecido" : "Cadastros removidos", id);
    }

    // Redraw changed fields only. | Redesenhe apenas o que mudou.
    void update(const J& pad, uint8_t selected) {
        if (!refresh.intervalMillis(60)) return;
        const auto active = pad.pairingId();
        screen.startWrite();
        if (shown != presses) {
            shown = presses;
            char count[18];
            snprintf(count, sizeof(count), "B1 x %u", presses);
            screen.fillRect(94, 1, 66, 18, bg);
            screen.setTextDatum(MR_DATUM);
            label(155, 10, count, yellow);
            screen.setTextDatum(ML_DATUM);
        }
        if (lastStatus != pad.status() || lastId != active) {
            lastStatus = pad.status();
            lastId = active;
            screen.fillRect(0, 23, 160, 21, bg);
            screen.fillCircle(9, 33, 4, active ? green : yellow);
            char title[26];
            if (active) snprintf(title, sizeof(title), "Conectado  #%02u", active);
            else snprintf(title, sizeof(title), "%s", lastStatus);
            label(18, 33, title, white, 2);
        }
        Row rows[3];
        unsigned used = 0;
        // A blocked controller is easy to spot, even with a long list.
        // | Priorize também os bloqueados. A lista completa fica no monitor.
        for (unsigned pass = 0; pass < 3 && used < 3; ++pass) {
            for (uint8_t id = 1; id <= J::pairingCapacity() && used < 3; ++id) {
                J::Pairing p;
                if (!J::pairing(id, p)) continue;
                const unsigned priority = (id == active || id == selected) ? 0 : p.blocked ? 1 : 2;
                if (pass != priority) continue;
                auto& r = rows[used++];
                r.id = id;
                r.model = p.model;
                r.blocked = p.blocked;
                r.active = id == active;
                r.selected = id == (selected ? selected : active);
            }
        }
        for (unsigned i = 0; i < 3; ++i) row(i, rows[i]);
        if (changed) {
            changed = false;
            screen.fillRect(0, 109, 160, 19, bg);
            label(5, 118, notice, ink);
        }
        screen.endWrite();
    }
};
