/**
 * @brief Example - Set the PS4 light bar color
 * | Exemplo - Ajuste a cor da barra de luz do PS4
 *
 * Connect a PS4-compatible controller. Press Cross for red, Circle for green,
 * Square for blue and Triangle to restore the player's default color.
 *     joystick.playerColor(255, 0, 0);
 * The three channels are red, green and blue. Each value ranges from 0 to 255.
 *
 * | Conecte um controle compatível com PS4. Aperte X para vermelho, círculo para verde,
 * quadrado para azul e triângulo para restaurar a cor padrão do jogador.
 *     joystick.playerColor(255, 0, 0);
 * Os três canais são vermelho, verde e azul. Cada valor vai de 0 a 255.
 *
 * @warning Some third-party controllers keep a white light. Check button presses in the Serial Monitor.
 * | Alguns controles genéricos mantêm a luz branca. Confira os toques no monitor serial.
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
    joystick.update(); // Keep searching even without a controller | Mantém a busca mesmo sem controle

    if (joystick.phase() != previousPhase) {
        Serial.println(joystick.status());
        if (joystick.connected()) {
            Serial.println(joystick.name());
            if (joystick.model() != ES_Joystick::Model::PS4) {
                Serial.println("Para testar a barra RGB, conecte um PS4.");
            }
        }
    }
    if (!joystick.connected()) return;
    if (joystick.model() != ES_Joystick::Model::PS4) return;

    // --- Change color only on a new press | Muda a cor apenas no início do toque ---
    if (joystick.justPressed(ES_Joystick::BUTTON1)) {        // Cross | X
        joystick.playerColor(255, 0, 0);
        Serial.println("X - vermelho solicitado");
    } else if (joystick.justPressed(ES_Joystick::BUTTON2)) { // Circle | Círculo
        joystick.playerColor(0, 255, 0);
        Serial.println("Círculo - verde solicitado");
    } else if (joystick.justPressed(ES_Joystick::BUTTON3)) { // Square | Quadrado
        joystick.playerColor(0, 0, 255);
        Serial.println("Quadrado - azul solicitado");
    } else if (joystick.justPressed(ES_Joystick::BUTTON4)) { // Triangle | Triângulo
        joystick.resetPlayerColor();
        Serial.println("Triângulo - cor padrão de J1 solicitada");
    }
}
