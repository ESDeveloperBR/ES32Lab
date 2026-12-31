/**
 * @brief Example - Read directions and buttons in the Serial Monitor
 * | Exemplo - Leia direções e botões no monitor serial
 *
 * Open the Serial Monitor at 115200 baud and connect one controller.
 * Move the D-pad, then press the main button. This expression detects a new press.
 *     joystick.justPressed(ES_Joystick::BUTTON1)
 * The same line handles X on a PS4 or MOCUTE and Enter on a TCQI.
 *
 * | Abra o monitor serial a 115200 bit/s e conecte um controle.
 * Mova o direcional e pressione o botão principal. Esta expressão detecta um novo toque.
 *     joystick.justPressed(ES_Joystick::BUTTON1)
 * A mesma linha aceita X no PS4 ou MOCUTE e Enter no TCQI.
 *
 * @warning Use the original ESP32 and ES32Lab 0.16.0 or later. ES_Joystick is included.
 * | Use o ESP32 original e a ES32Lab 0.16.0 ou posterior. A classe ES_Joystick faz parte da biblioteca.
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
    // --- Connection changes | Mudanças de conexão ---
    const auto previousPhase = joystick.phase();
    joystick.update(); // Keep searching even without a controller | Mantém a busca mesmo sem controle

    if (joystick.phase() != previousPhase) {
        Serial.println(joystick.status());
        if (joystick.connected()) Serial.println(joystick.name());
    }
    if (!joystick.connected()) return;

    // --- A diagonal can trigger two directions | Uma diagonal pode ativar duas direções ---
    if (joystick.justPressed(ES_Joystick::UP))    Serial.println("Cima");
    if (joystick.justPressed(ES_Joystick::DOWN))  Serial.println("Baixo");
    if (joystick.justPressed(ES_Joystick::LEFT))  Serial.println("Esquerda");
    if (joystick.justPressed(ES_Joystick::RIGHT)) Serial.println("Direita");

    // --- One line per press | Uma linha por toque ---
    if (joystick.justPressed(ES_Joystick::BUTTON1)) Serial.println("Botão 1");
    if (joystick.justPressed(ES_Joystick::BUTTON2)) Serial.println("Botão 2");
    if (joystick.justPressed(ES_Joystick::BUTTON3)) Serial.println("Botão 3");
    if (joystick.justPressed(ES_Joystick::BUTTON4)) Serial.println("Botão 4");
    if (joystick.justPressed(ES_Joystick::START))   Serial.println("Start");
}
