/**
 * @brief Example - Read several reports per game frame
 * | Exemplo - Leia vários relatórios por quadro de um jogo
 *
 * Press B1 twice, then hold it. Each press adds one, even if a release
 * arrives in the same batch. The serial monitor shows the queue every second.
 *     joystick.updateBatch(12, onInput);
 *
 * | Toque duas vezes em B1 e depois mantenha o botão apertado. Cada pressão
 * soma um, mesmo que a soltura chegue no mesmo lote. A serial mostra a fila
 * a cada segundo.
 *     joystick.updateBatch(12, onInput);
 *
 * @warning Read transitions inside onInput. Never call update() from this callback.
 * | Leia as transições em onInput. Nunca chame update() dentro dessa função.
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
#include <ES32Lab.h>     // ES32Lab timers | Temporizadores da ES32Lab

ES_Joystick joystick;
ES_TimeInterval frameTimer, summaryTimer;
unsigned presses = 0, releases = 0, largestBatch = 0;

// --- Observe every sample in order | Observa cada amostra em ordem ---
void onInput(const ES_Joystick& pad, ES_Joystick::BatchEvent event) {
    if (event == ES_Joystick::BatchEvent::SESSION) {
        Serial.println(pad.status());
        return; // Keep totals across connections | Preserva totais entre conexões
    }
    if (pad.justPressed(ES_Joystick::BUTTON1)) ++presses;
    if (pad.justReleased(ES_Joystick::BUTTON1)) ++releases;
}

void setup() {
    Serial.begin(115200);
    Serial.print("ES32Lab LIB: ");
    Serial.println(ES32LAB_VERSION);
    if (!joystick.begin()) Serial.println("Falha ao iniciar o joystick");
}

void loop() {
    // --- Simulate a 20 ms frame | Simula um quadro de 20 ms ---
    if (!frameTimer.intervalMillis(20)) {
        delay(1); // Yield to the system | Cede tempo ao sistema
        return;
    }
    const unsigned count = joystick.updateBatch(12, onInput);
    if (count > largestBatch) largestBatch = count;

    // --- One summary per second | Um resumo por segundo ---
    if (summaryTimer.intervalMillis(1000)) {
        Serial.printf("%s %s B1=%u solturas=%u lote=%u fila=%u/%u pico=%u perdas=%lu\n",
                      joystick.status(), joystick.name(), presses, releases, largestBatch,
                      unsigned(joystick.queueCount()), unsigned(joystick.queueCapacity()),
                      unsigned(joystick.queuePeak()), (unsigned long)joystick.dropped());
        largestBatch = 0;
    }
}
