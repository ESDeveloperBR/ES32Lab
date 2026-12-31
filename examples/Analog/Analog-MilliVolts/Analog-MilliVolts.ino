/**
 * @brief Use readMilliVolts() to print the voltage at P36 in millivolts.
 * | Use readMilliVolts() para mostrar a tensão de P36 em milivolts.
 * The driver uses factory data if available, otherwise a nominal reference.
 * | O driver usa dados de fábrica quando disponíveis ou uma referência nominal.
 *
 * Setup | Preparação
 * With power off, bridge POT1 and P36 on the blue POT1/P36/LDR selector.
 * | Com a placa desligada, ligue POT1 a P36 no seletor azul POT1/P36/LDR.
 * Leave the camera disconnected and keep external wires off P36.
 * | Deixe a câmera desconectada e P36 sem fios externos.
 * Set POT1 near the center. Open Serial Monitor at 115200 baud.
 * | Deixe POT1 perto do centro. Abra o Monitor Serial a 115200 baud.
 *
 * What to observe | O que observar
 * Turn POT1 slowly. A reading of 1500 means about 1.5 V at the pin.
 * | Gire POT1 devagar. O número 1500 indica cerca de 1,5 V no pino.
 * 65535 means unavailable. Use Analog-Reading to check the recommended range
 * of 150 to 2450 mV and detect clipping before using the voltage in calculations.
 * | 65535 indica tensão indisponível. Antes de usar a tensão em cálculos, veja
 * | Analog-Reading para verificar a faixa de 150 a 2450 mV e detectar recorte.
 *
 * @warning Install both libraries, even if you don't use the display.
 * | Instale as duas bibliotecas, mesmo que não use o display.
 *   - ES32Lab: https://github.com/ESDeveloperBR/ES32Lab
 *   - TFT_eSPI_ES32Lab: https://github.com/ESDeveloperBR/TFT_eSPI_ES32Lab
 *
 * @see Official documentation: https://github.com/ESDeveloperBR/ES32Lab/tree/main/src/ES_Analog#readme
 * | Documentação oficial: https://github.com/ESDeveloperBR/ES32Lab/tree/main/src/ES_Analog#readme
 *
 * @see Have any questions? Ask the ES32Lab AI assistant: https://ia.esdeveloper.com.br/
 * | Ficou com alguma dúvida? Pergunte à inteligência artificial da ES32Lab: https://ia.esdeveloper.com.br/
 *
 * @see Official board: https://www.esdeveloper.com.br
 * | Placa oficial disponível em: https://www.esdeveloper.com.br
 */

#include <Arduino.h>
#include <ES32Lab.h>     // ES32Lab library | Biblioteca ES32Lab

ES_Analog sensor(P_POT1);

void setup() {
    Serial.begin(115200);
    sensor.begin();
}

void loop() {
    Serial.println(sensor.readMilliVolts());
    delay(500);
}
