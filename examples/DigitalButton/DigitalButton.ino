/**
 * @brief Simple example using ES_DigitalButton with the ESP32 BOOT button.
 * | Exemplo simples usando ES_DigitalButton com o botão BOOT do ESP32.
 *
 * The ESP32 BOOT button is usually connected to GPIO 0 and is active in LOW.
 * Therefore, the second parameter is false.
 *
 * | O botão BOOT do ESP32 normalmente está conectado à GPIO 0 e é ativo em LOW.
 * Por isso, o segundo parâmetro é false.
 *
 * @warning Install both libraries, even if you don't use the display.
 * | Instale as duas bibliotecas, mesmo que não use o display.
 *   - ES32Lab: https://github.com/ESDeveloperBR/ES32Lab
 *   - TFT_eSPI_ES32Lab: https://github.com/ESDeveloperBR/TFT_eSPI_ES32Lab
 *
 * @see Official documentation: https://github.com/ESDeveloperBR/ES32Lab/tree/main/src/ES_DigitalButton#readme
 * | Documentação oficial: https://github.com/ESDeveloperBR/ES32Lab/tree/main/src/ES_DigitalButton#readme
 *
 * @see Have any questions? Ask the ES32Lab AI assistant: https://ia.esdeveloper.com.br/
 * | Ficou com alguma dúvida? Pergunte à inteligência artificial da ES32Lab: https://ia.esdeveloper.com.br/
 *
 * @see Official board: https://www.esdeveloper.com.br
 * | Placa oficial disponível em: https://www.esdeveloper.com.br
 */

#include <Arduino.h>
#include <ES32Lab.h>

ES_DigitalButton button; // Digital button object. | Objeto do botão digital.

void setup() {
    Serial.begin(115200); // Starts serial communication. | Inicia a comunicação serial.
    button.begin(0, false); // GPIO 0, active LOW. | GPIO 0, ativo em LOW.
}

void loop() {
    if (button.press()) {
        Serial.println("Button pressed. | Botão pressionado.");
    }

    if (button.hold()) {
        Serial.println("Button held. | Botão segurado.");
    }

    if (button.release()) {
        Serial.println("Button released. | Botão solto.");
    }

    delay(100); // Reduces repeated hold messages. | Reduz mensagens repetidas do estado segurado.
}
