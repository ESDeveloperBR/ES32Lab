/**
 * @brief Example - Count presses across controller changes
 * | Exemplo - Conte toques entre trocas de controle
 *
 * Press B1, hold it and release it. The counter increases only at the start of a press.
 *     joystick.justPressed(ES_Joystick::BUTTON1)
 * Turn the controller off, wait for the search and connect another one.
 * The sketch owns the counter, so its value survives the switch until the board restarts.
 *
 * | Pressione B1, mantenha o botão apertado e solte. A contagem só aumenta no início do toque.
 *     joystick.justPressed(ES_Joystick::BUTTON1)
 * Desligue o controle, aguarde a busca e conecte outro.
 * O programa guarda a contagem entre as trocas até a placa reiniciar.
 *
 * @warning TCQI sends short pulses. A disconnect clears the state without a release event.
 * | O TCQI envia pulsos curtos. A desconexão limpa o estado sem gerar um evento de soltura.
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
unsigned total = 0;   // Keep the count outside loop() | Guarda a contagem fora do loop()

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
        if (joystick.connected()) Serial.println(joystick.name());
    }
    if (!joystick.connected()) return;

    // --- Read both events before the next update | Leia os dois eventos antes da próxima atualização ---
    if (joystick.justPressed(ES_Joystick::BUTTON1)) {
        ++total; // Count once, even if held | Soma uma vez, mesmo ao manter pressionado
        Serial.printf("B1 x %u\n", total);
    }
    if (joystick.justReleased(ES_Joystick::BUTTON1)) {
        Serial.println("B1 solto");
    }
}
