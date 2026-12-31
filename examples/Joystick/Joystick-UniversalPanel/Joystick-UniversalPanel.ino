/**
 * @brief Example - Display joystick input on the ES32Lab TFT
 * | Exemplo - Exiba os comandos no TFT da ES32Lab
 *
 * Connect one controller. Move the D-pad and press B1 to increment the on-screen total.
 *     panel.update(joystick, shownDirections, shownButtons, total);
 * The sketch reads input continuously. The panel redraws only the fields that changed.
 * Send ? through the Serial Monitor at 115200 baud for connection statistics.
 *
 * | Conecte um controle. Mova o direcional e pressione B1 para aumentar o total na tela.
 *     panel.update(joystick, shownDirections, shownButtons, total);
 * O programa lê os comandos continuamente. O painel redesenha apenas os campos alterados.
 * Envie ? pelo monitor serial a 115200 bit/s para consultar as estatísticas de conexão.
 *
 * @note panel.begin() deselects the microSD card before starting the TFT.
 * | panel.begin() desmarca o cartão microSD antes de iniciar o display.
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
#include <ES32Lab.h>     // ES32Lab library | Biblioteca ES32Lab
#include <UniversalPanel.h> // TFT dashboard | Painel do display TFT

ES_Joystick joystick; // One controller, automatic detection | Um controle, identificação automática
UniversalPanel panel; // Shared layout for all three profiles | Painel comum aos três perfis
ES_TimeInterval refreshTimer, summaryTimer, directionTimer, buttonTimers[5];
unsigned largestBatch = 0; // Since last summary | Desde o último resumo
unsigned total = 0; // Keep the count across connections | Mantém o total entre conexões
uint8_t shownDirections = 0, shownButtons = 0;

// --- Serial diagnostics | Diagnóstico pela serial ---
void printSummary() {
    Serial.printf("ES_Joystick " ES_JOYSTICK_VERSION " %s %s B1=%u rel=%lu perdas=%lu recusas=%lu heap=%u min=%u fila=%u/%u pico=%u lote=%u\n",
                  joystick.status(), joystick.name(), total, (unsigned long)joystick.packets(),
                  (unsigned long)joystick.dropped(), (unsigned long)joystick.rejected(),
                  ESP.getFreeHeap(), ESP.getMinFreeHeap(), unsigned(joystick.queueCount()),
                  unsigned(joystick.queueCapacity()), unsigned(joystick.queuePeak()), largestBatch);
    largestBatch = 0;
}

void setup() {
    // --- Serial monitor | Monitor serial ---
    Serial.begin(115200);
    Serial.print("ES32Lab LIB: ");
    Serial.println(ES32LAB_VERSION);

    panel.begin(); // Prepare the TFT and draw the layout | Prepara o display e desenha o painel

    Serial.println("ES_Joystick " ES_JOYSTICK_VERSION " universal J1 | TCQI / MOCUTE-032 / PS4");
    if (!joystick.begin(&Serial)) Serial.println("Falha ao iniciar o joystick");
}

// --- Count once per press | Soma uma vez por toque ---
void handleInput() {
    if (joystick.justPressed(ES_Joystick::BUTTON1)) {
        ++total;
        Serial.printf("Ação B1 total=%u\n", total);
    }
    // Store each direction and button in its own bit | Reserva um bit por direção e botão
    const uint8_t directions = (joystick.up() ? 1 : 0) | (joystick.down() ? 2 : 0) |
                               (joystick.left() ? 4 : 0) | (joystick.right() ? 8 : 0);
    const uint8_t buttons = (joystick.button1() ? 1 : 0) | (joystick.button2() ? 2 : 0) |
                            (joystick.button3() ? 4 : 0) | (joystick.button4() ? 8 : 0) |
                            (joystick.start() ? 16 : 0);
    // Keep short taps visible on the screen only | Prolonga os toques curtos apenas na tela
    if (directions) {
        shownDirections = directions;
        directionTimer.resetMillis();
    }
    shownButtons |= buttons;
    for (unsigned i = 0; i < 5; ++i) {
        if (buttons & (1u << i)) buttonTimers[i].resetMillis();
    }
}

// --- Handle each event before drawing | Trata cada evento antes do desenho ---
void processReport(const ES_Joystick& pad, ES_Joystick::BatchEvent event) {
    static ES_Joystick::InputState previous;
    const auto& current = pad.input();
    if (event == ES_Joystick::BatchEvent::SESSION || previous.model != current.model ||
        previous.mode != current.mode) {
        shownDirections = shownButtons = 0; // Clear old highlights | Limpa os destaques anteriores
    }
    if (event == ES_Joystick::BatchEvent::REPORT && current.differs(previous)) {
        handleInput();
        if (previous.model != current.model || previous.buttons != current.buttons ||
            previous.directions != current.directions || previous.mode != current.mode ||
            previous.confirmed != current.confirmed) {
            Serial.printf("J1 %s modo=%d d=%X b=%04X B1=%u solta=%u total=%u\n", joystick.name(),
                          int(current.mode), current.directions, current.buttons, joystick.button1(),
                          joystick.justReleased(ES_Joystick::BUTTON1), total);
        }
    }
    previous = current;
}

void loop() {
    // --- Limit each batch so the display can refresh | Limita cada lote para atualizar o display ---
    const unsigned count = joystick.updateBatch(12, processReport);
    if (count > largestBatch) largestBatch = count;

    // --- Draw at most every 20 ms | Aguarda pelo menos 20 ms entre desenhos ---
    if (refreshTimer.intervalMillis(20)) {
        const auto& current = joystick.input();
        if (!current.directions && shownDirections && directionTimer.intervalMillis(270)) {
            shownDirections = 0;
        }
        // Clear each released button after 270 ms | Apaga cada botão solto após 270 ms
        for (unsigned i = 0; i < 5; ++i) {
            const uint8_t mask = 1u << i;
            if ((shownButtons & mask) && !(current.buttons & mask) &&
                buttonTimers[i].intervalMillis(270)) {
                shownButtons &= ~mask;
            }
        }
        panel.update(joystick, shownDirections, shownButtons, total);
    }

    // --- Type ? for a summary | Digite ? para consultar o resumo ---
    if (Serial.available() && Serial.read() == '?') printSummary();
    if (summaryTimer.intervalMillis(5000)) printSummary();
    yield();
}
