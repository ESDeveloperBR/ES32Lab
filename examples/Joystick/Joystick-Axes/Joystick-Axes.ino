/**
 * @brief Example - Read sticks and triggers
 * | Exemplo - Leia os analógicos e os gatilhos
 *
 * Move the left stick slowly while watching the Serial Monitor at 115200 baud.
 *     joystick.x()
 *     joystick.y()
 * Each axis runs from -512 to +511. Right and down are positive.
 * On a PS4 controller, also try the right stick and both triggers (0 to 255).
 *
 * | Mova o analógico esquerdo devagar e observe o monitor serial a 115200 bit/s.
 *     joystick.x()
 *     joystick.y()
 * Cada eixo vai de -512 a +511. Direita e baixo são positivos.
 * No PS4, experimente também o analógico direito e os dois gatilhos (0 a 255).
 *
 * @warning TCQI and MOCUTE KEY use digital steps. Some PS4-compatible triggers are digital too.
 * | O TCQI e o MOCUTE em KEY usam passos digitais. Alguns controles de PS4 também têm gatilhos digitais.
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

ES_Joystick joystick; // One player, automatic detection | Um jogador, identificação automática
ES_TimeInterval printTimer; // Limit serial output only | Limita apenas a saída serial

void setup() {
    // --- Serial monitor | Monitor serial ---
    Serial.begin(115200);
    Serial.print("ES32Lab LIB: ");
    Serial.println(ES32LAB_VERSION);

    // --- Start the search | Inicia a busca ---
    if (!joystick.begin()) {
        Serial.println("Falha ao iniciar o Bluetooth");
        return;
    }
    Serial.println(joystick.status()); // Show the initial state | Mostra o estado inicial
}

void loop() {
    const auto previousPhase = joystick.phase();
    const bool changed = joystick.update(); // Keep searching even without a controller | Mantém a busca mesmo sem controle

    if (joystick.phase() != previousPhase) {
        Serial.println(joystick.status());
        if (joystick.connected()) Serial.println(joystick.name());
    }
    if (!joystick.connected()) return;

    // --- Keep short digital pulses | Preserva os pulsos digitais curtos ---
    const auto& state = joystick.input(); // Read before the next update | Leia antes do próximo update
    const bool mini = state.model == ES_Joystick::Model::MINI;
    const bool keys = mini && state.mode == ES_Joystick::Mode::KEY;
    if (keys || state.model == ES_Joystick::Model::TCQI) {
        // Only print changes | Imprime apenas as mudanças
        if (!changed) return;
    } else if (!printTimer.intervalMillis(150)) {
        return; // Keep polling between samples | Continua lendo entre amostras
    }

    // --- Identify the switch position | Identifica a posição da chave ---
    if (mini) {
        if (!joystick.modeConfirmed()) Serial.print("? "); // Move to confirm | Mova para confirmar
        if (keys) Serial.print("KEY ");
        if (state.mode == ES_Joystick::Mode::GAME) Serial.print("GAME ");
    }

    // --- Main axes and optional inputs | Eixos principais e entradas opcionais ---
    Serial.printf("X=%d Y=%d", joystick.x(), joystick.y());
    if (state.model == ES_Joystick::Model::PS4) {
        Serial.printf(" RX=%d RY=%d L2=%d R2=%d", state.rx, state.ry, state.l2, state.r2);
    }
    Serial.println();
}
