/**
 * @brief Example - Test the PS4 light bar and both vibration motors together
 * | Exemplo - Teste a barra de luz e os dois motores de vibração do PS4 juntos
 *
 * Press L1 or R1 for a short pulse. Press Triangle and then Cross while both motors
 * are running. The light changes without extending the pulse. Circle stops the
 * motors. Square restores the player's color.
 *     joystick.vibrate(150, 180, 1800);
 *
 * | Pressione L1 ou R1 para um pulso curto. Aperte triângulo e depois X enquanto
 * os dois motores vibram. A cor muda sem prolongar o pulso. Círculo para os
 * motores. Quadrado restaura a cor do jogador.
 *     joystick.vibrate(150, 180, 1800);
 *
 * @warning The TFT shows local commands. Check the actual light and motors on your controller.
 * | O TFT mostra os comandos locais. Confira a luz e a vibração no seu controle.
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
uint8_t colorIndex = 0; // Zero selects the player color | Zero seleciona a cor do jogador

// --- RGB and vibration commands | Comandos de cor e vibração ---
ES_Joystick::Color colorFor(uint8_t index) {
    if (index == 1) return {255, 0, 0};
    if (index == 2) return {0, 255, 0};
    if (index == 3) return {0, 0, 255};
    return joystick.playerColor();
}

void processReport(const ES_Joystick& pad, ES_Joystick::BatchEvent event) {
    if (event == ES_Joystick::BatchEvent::SESSION) {
        colorIndex = 0; // New controller, default color | Novo controle, cor padrão
        return;
    }
    if (!pad.connected() || pad.model() != ES_Joystick::Model::PS4) return;

    // Cross cycles through RGB, Square restores J1 | X alterna as cores, quadrado restaura J1
    const bool restore = pad.justPressed(ES_Joystick::BUTTON3);
    if (restore || pad.justPressed(ES_Joystick::BUTTON1)) {
        const uint8_t next = restore ? 0 : colorIndex % 3 + 1;
        const auto color = colorFor(next);
        if (joystick.setRGB(color.r, color.g, color.b)) {
            colorIndex = next;
            Serial.printf("J1 cor solicitada RGB=%u,%u,%u\n", color.r, color.g, color.b);
        } else {
            Serial.println("J1 comando RGB recusado");
        }
    }

    // Give Circle priority over a new pulse | Círculo tem prioridade sobre um novo pulso
    if (pad.justPressed(ES_Joystick::BUTTON2)) {
        Serial.println(joystick.stopVibration() ? "J1 parada solicitada" : "J1 parada recusada");
        return;
    }
    const bool both = pad.justPressed(ES_Joystick::BUTTON4); // Triangle | Triângulo
    const uint8_t left = both || pad.justPressed(ES_Joystick::L1) ? 150 : 0;
    const uint8_t right = both || pad.justPressed(ES_Joystick::R1) ? 180 : 0;
    if (left || right) {
        const uint16_t duration = both ? 1800 : 360;
        if (joystick.vibrate(left, right, duration)) {
            Serial.printf("J1 pulso solicitado E=%u D=%u ms=%u\n", left, right, duration);
        } else {
            Serial.println("J1 comando de vibração recusado");
        }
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
    const uint16_t yellow = displayColor(ES_Joystick::Color::defaultFor(1));
    screen.fillRoundRect(4, 3, 22, 17, 4, yellow);
    screen.setTextColor(background, yellow);
    screen.drawString("J1", 15, 12, 1);
    screen.setTextColor(white, background);
    screen.drawString("PS4", 43, 12, 2);
    screen.drawString("L1 ESQ", 22, 55, 1);
    screen.drawString("R1 DIR", 22, 73, 1);
    screen.fillRect(4, 86, 152, 1, track);

    // Match each symbol to its button | Associa cada símbolo ao botão correspondente
    screen.drawLine(6, 95, 14, 103, displayColor({90, 165, 255}));
    screen.drawLine(6, 103, 14, 95, displayColor({90, 165, 255}));
    screen.drawRect(85, 95, 9, 9, displayColor({255, 145, 220}));
    screen.drawTriangle(10, 110, 5, 119, 15, 119, displayColor({70, 245, 170}));
    screen.drawCircle(89, 115, 5, displayColor({255, 110, 90}));
    screen.setTextColor(caption, background);
    screen.drawString("Trocar cor", 49, 100, 1);
    screen.drawString("Padrao", 118, 100, 1);
    screen.drawString("Ambos", 34, 116, 1);
    screen.drawString("Parar", 115, 116, 1);
}

void drawMotor(int y, uint8_t level) {
    // Fourteen segments and the exact intensity | Catorze segmentos e a intensidade exata
    const int active = (level * 14 + 254) / 255;
    const uint16_t fill = displayColor({64, 215, 186});
    for (int i = 0; i < 14; ++i) {
        screen.fillRect(46 + i * 6, y - 5, 5, 10, i < active ? fill : track);
    }
    char text[4];
    snprintf(text, sizeof(text), "%3u", unsigned(level));
    screen.setTextColor(level ? white : caption, background);
    screen.drawString(text, 146, y, 1);
}

// --- Redraw only changed fields | Redesenha apenas os campos alterados ---
void refreshPanel() {
    static int lastPhase = -1, lastColor = -1, lastLeft = -1, lastRight = -1, lastId = -1;
    const bool ready = joystick.connected() && joystick.model() == ES_Joystick::Model::PS4;
    const int phase = int(joystick.phase());
    const int id = ready ? joystick.deviceId() : 0;
    const int swatch = ready && ES_JOY_RGB && ES_JOY_PS4 ? colorIndex : 4;
    const int left = ready ? joystick.leftMotor() : 0;
    const int right = ready ? joystick.rightMotor() : 0;
    if (phase != lastPhase || id != lastId) {
        char status[20];
        if (ready) {
            snprintf(status, sizeof(status), "Conectado #%02u", unsigned(id));
        } else {
            snprintf(status, sizeof(status), "%s", joystick.connected() ? "Requer PS4" : joystick.status());
        }
        screen.fillRect(61, 3, 99, 17, background);
        screen.setTextColor(ready ? displayColor({64, 215, 186}) : caption, background);
        screen.drawString(status, 110, 12, 1);
        lastPhase = phase;
        lastId = id;
    }
    if (swatch != lastColor) {
        const char* labels[] = {"RGB   AMARELO", "RGB   VERMELHO", "RGB   VERDE", "RGB   AZUL", "RGB   ---"};
        const uint16_t fill = ready && swatch < 4 ? displayColor(colorFor(colorIndex)) : track;
        screen.fillRoundRect(4, 24, 152, 19, 4, fill);
        screen.setTextColor(swatch >= 3 ? white : background, fill);
        screen.drawString(labels[swatch], 80, 34, 1);
        lastColor = swatch;
    }
    if (left != lastLeft) drawMotor(55, left);
    if (right != lastRight) drawMotor(73, right);
    if ((lastLeft > 0 || lastRight > 0) && !left && !right) Serial.println("J1 motores E=0 D=0");
    lastLeft = left;
    lastRight = right;
}

void setup() {
    Serial.begin(115200);
    Serial.print("ES32Lab LIB: ");
    Serial.println(ES32LAB_VERSION);
    drawLayout();
    Serial.println("ES_Joystick " ES_JOYSTICK_VERSION " | J1 PS4 | RGB + vibração");
    if (!joystick.begin(&Serial)) Serial.println("Falha ao iniciar o joystick");
}

void loop() {
    // Keep polling during each pulse | Continue lendo o controle durante cada pulso
    joystick.updateBatch(12, processReport);
    if (refreshTimer.intervalMillis(20)) refreshPanel();
    if (summaryTimer.intervalMillis(5000)) {
        Serial.printf("ES_Joystick " ES_JOYSTICK_VERSION " J1 %s %s E=%u D=%u pico=%u perdas=%lu\n",
                      joystick.status(), joystick.name(), joystick.leftMotor(), joystick.rightMotor(),
                      unsigned(joystick.queuePeak()), (unsigned long)joystick.dropped());
    }
    yield();
}
