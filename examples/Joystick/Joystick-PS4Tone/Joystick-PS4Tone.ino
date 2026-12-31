/**
 * @brief Example - Play a tone through the PS4 controller speaker
 * | Exemplo - Emita um som pelo alto-falante do controle de PS4
 *
 * Press Cross for a short beep. Compare Square and Triangle at the same
 * duration. Press R1 for a longer tone, then L1 to change the light and
 * pulse both motors during playback. Circle stops the sound.
 *     joystick.tone(1000, 200);
 *
 * | Pressione X para um bipe curto. Compare quadrado e triângulo com a mesma
 * duração. Pressione R1 para um som mais longo e L1 para trocar a cor e
 * acionar os dois motores durante o som. Círculo interrompe o som.
 *     joystick.tone(1000, 200);
 *
 * @warning The TFT shows local commands. Listen to the controller without headphones.
 * | O TFT mostra os comandos locais. Escute o controle sem fones conectados.
 *
 * @note Local manual | Manual local: src/ES_Joystick/README.md
 *
 * @warning Install both libraries, even if you don't use the display.
 * | Instale as duas bibliotecas, mesmo que não use o display.
 *   - ES32Lab: https://github.com/ESDeveloperBR/ES32Lab
 *   - TFT_eSPI_ES32Lab: https://github.com/ESDeveloperBR/TFT_eSPI_ES32Lab
 *
 * @see Official documentation: https://github.com/ESDeveloperBR/ES32Lab/tree/main/src/ES_Joystick#readme
 * | Documentação oficial: https://github.com/ESDeveloperBR/ES32Lab/tree/main/src/ES_Joystick#readme
 *
 * @see Have any questions? Ask the ES32Lab AI assistant: https://ia.esdeveloper.com.br/
 * | Ficou com alguma dúvida? Pergunte à inteligência artificial da ES32Lab: https://ia.esdeveloper.com.br/
 *
 * @see Official board: https://www.esdeveloper.com.br
 * | Placa oficial disponível em: https://www.esdeveloper.com.br
 */

#include <Arduino.h>
#include <ES32Lab.h>     // Board, TFT and timers | Placa, TFT e temporizadores

ES_Joystick joystick;
ES_TFT screen;
ES_TimeInterval refreshTimer, summaryTimer;
uint16_t frequencyHz = 0, durationMs = 0;
bool blue = false, toneRejected = false;

// --- One tone per button press | Um som por toque no botão ---
void playTone(uint16_t hz, uint16_t ms) {
    toneRejected = !joystick.tone(hz, ms);
    if (!toneRejected) {
        frequencyHz = hz;
        durationMs = ms;
    }
    Serial.printf("J1 tom %u Hz %u ms %s\n", unsigned(hz), unsigned(ms),
                  toneRejected ? "recusado" : "solicitado");
}

ES_Joystick::Color lightColor(bool useBlue) {
    return useBlue ? ES_Joystick::Color{0, 0, 255} : joystick.playerColor();
}

void processReport(const ES_Joystick& pad, ES_Joystick::BatchEvent event) {
    if (event == ES_Joystick::BatchEvent::SESSION) {
        frequencyHz = durationMs = 0;
        blue = toneRejected = false;
        return;
    }
    if (!pad.connected() || pad.model() != ES_Joystick::Model::PS4) return;

    // Circle takes priority over a new tone | Círculo tem prioridade sobre um novo som
    if (pad.justPressed(ES_Joystick::BUTTON2)) {
        Serial.println(joystick.noTone() ? "J1 parada solicitada" : "J1 parada recusada");
        return;
    }
    if (pad.justPressed(ES_Joystick::BUTTON1)) playTone(1000, 200);      // Cross | X
    else if (pad.justPressed(ES_Joystick::BUTTON3)) playTone(500, 400);  // Square | Quadrado
    else if (pad.justPressed(ES_Joystick::BUTTON4)) playTone(1500, 400); // Triangle | Triângulo
    else if (pad.justPressed(ES_Joystick::R1)) playTone(800, 1800);      // Long tone | Som longo

    // Change both outputs during playback | Altere as duas saídas durante o som
    if (pad.justPressed(ES_Joystick::L1)) {
        if (!joystick.toneActive()) {
            Serial.println("J1 toque em R1 e depois em L1 durante o som");
            return;
        }
        const auto color = lightColor(!blue);
        const bool rgb = joystick.setRGB(color.r, color.g, color.b);
        if (rgb) blue = !blue;
        const bool pulse = joystick.vibrate(150, 180, 360);
        Serial.printf("J1 L1 cor=%s pulso=%s\n", rgb ? (blue ? "azul" : "amarelo") : "recusada",
                      pulse ? "360 ms" : "recusado");
    }
}

// --- Fixed 160 x 128 layout | Desenho fixo de 160 x 128 pixels ---
constexpr uint16_t background = 0x1082, track = 0x3186, caption = 0xBDF7, white = 0xFFFF;

uint16_t displayColor(ES_Joystick::Color color) {
#if defined(ES_JOY_TFT_RGB) && ES_JOY_TFT_RGB
    return color.rgb565();
#else
    return color.bgr565(); // ES32Lab panel channel order | Ordem dos canais no TFT da ES32Lab
#endif
}

void drawLayout() {
    pinMode(CS_SD, OUTPUT);
    digitalWrite(CS_SD, HIGH); // Deselect the card before TFT setup | Desmarca o cartão antes de iniciar o display
    screen.init();
    screen.setRotation(3);
    screen.setTextDatum(MC_DATUM);
    screen.fillScreen(background);
    screen.setTextColor(white, background);
    screen.drawString("PS4", 43, 12, 2);
    screen.fillRect(4, 68, 152, 1, track);

    // Button guide | Guia de botões
    const uint16_t cross = displayColor({90, 165, 255});
    screen.drawLine(7, 76, 15, 84, cross);
    screen.drawLine(7, 84, 15, 76, cross);
    screen.drawRect(86, 76, 9, 9, displayColor({255, 145, 220}));
    screen.drawTriangle(11, 92, 6, 101, 16, 101, displayColor({70, 245, 170}));
    screen.drawCircle(90, 97, 5, displayColor({255, 110, 90}));
    screen.drawString("R1", 11, 115, 1);
    screen.drawString("L1", 90, 115, 1);
    screen.setTextColor(caption, background);
    screen.drawString("1000 Hz", 46, 81, 1);
    screen.drawString("500 Hz", 121, 81, 1);
    screen.drawString("1500 Hz", 46, 98, 1);
    screen.drawString("Parar", 118, 98, 1);
    screen.drawString("800 Hz", 43, 115, 1);
    screen.drawString("Cor + vib", 130, 115, 1);
}

// --- Redraw only changed fields | Redesenhe apenas os campos alterados ---
void refreshPanel() {
    static int lastPhase = -1, lastId = -1, lastLight = -1, lastHz = -1, lastState = -1;
    const bool ready = joystick.connected() && joystick.model() == ES_Joystick::Model::PS4;
    const int phase = int(joystick.phase());
    const int id = ready ? joystick.deviceId() : 0;
    const int light = ready && ES_JOY_RGB && ES_JOY_PS4 ? int(blue) : 2;
    const uint16_t green = displayColor({64, 215, 186});
    if (phase != lastPhase || id != lastId) {
        char status[20];
        if (ready) snprintf(status, sizeof(status), "Conectado #%02u", unsigned(id));
        else snprintf(status, sizeof(status), "%s", joystick.connected() ? "Requer PS4" : joystick.status());
        screen.fillRect(61, 3, 99, 17, background);
        screen.setTextColor(ready ? green : caption, background);
        screen.drawString(status, 110, 12, 1);
        lastPhase = phase;
        lastId = id;
    }
    if (light != lastLight) {
        const uint16_t fill = light == 2 ? track : displayColor(lightColor(blue));
        screen.fillRoundRect(4, 3, 22, 17, 4, fill);
        screen.setTextColor(light == 0 ? background : white, fill);
        screen.drawString("J1", 15, 12, 1);
        lastLight = light;
    }

    // Keep the last accepted tone visible | Mantenha o último som aceito visível
    const bool active = ready && joystick.toneActive();
    const int state = !ready ? 0 : toneRejected ? 1 : active ? 2 : frequencyHz ? 3 : 4;
    if (state != lastState || frequencyHz != lastHz) {
        char details[24];
        snprintf(details, sizeof(details), "%u Hz   %u ms", unsigned(frequencyHz), unsigned(durationMs));
        const uint16_t fill = active ? green : track;
        screen.fillRoundRect(4, 24, 152, 23, 4, fill);
        screen.setTextColor(active ? background : white, fill);
        screen.drawString(ready && frequencyHz ? details : "Som do PS4", 80, 36, 2);
        const char* labels[] = {"Aguardando PS4", "Pedido recusado", "Som ativo", "Som parado", "Toque em X"};
        screen.fillRect(4, 49, 152, 16, background);
        screen.setTextColor(active ? green : caption, background);
        screen.drawString(labels[state], 80, 57, 1);
        if (state == 3 && lastState == 2) Serial.println("J1 som inativo");
        lastState = state;
        lastHz = frequencyHz;
    }
}

void setup() {
    Serial.begin(115200);
    Serial.print("ES32Lab LIB: ");
    Serial.println(ES32LAB_VERSION);
    drawLayout();
    Serial.println("ES_Joystick " ES_JOYSTICK_VERSION " | J1 PS4 | Tom no alto-falante");
    if (!joystick.begin(&Serial)) Serial.println("Falha ao iniciar o joystick");
}

void loop() {
    // Keep reading the pad during playback | Continue lendo o controle durante o som
    joystick.updateBatch(12, processReport);
    if (refreshTimer.intervalMillis(20)) refreshPanel();
    if (summaryTimer.intervalMillis(5000)) {
        Serial.printf("ES_Joystick " ES_JOYSTICK_VERSION " J1 %s %s som=%u E=%u D=%u pico=%u perdas=%lu\n",
                      joystick.status(), joystick.name(), unsigned(joystick.toneActive()),
                      unsigned(joystick.leftMotor()), unsigned(joystick.rightMotor()),
                      unsigned(joystick.queuePeak()), (unsigned long)joystick.dropped());
    }
    yield();
}
