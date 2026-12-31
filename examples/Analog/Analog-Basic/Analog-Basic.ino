/**
 * @brief Use read() to print the filtered ADC count for POT1.
 * | Use read() para mostrar a contagem filtrada de POT1.
 * begin() takes the default settings. Each read() averages six of eight samples.
 * | begin() usa o padrão. Cada read() descarta o menor e o maior valor de oito
 * | amostras e calcula a média das seis restantes.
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
 * Turn POT1 slowly. The number changes every half second and ranges from 0 to 4095.
 * | Gire POT1 devagar. A cada meio segundo aparece um número entre 0 e 4095.
 * 65535 means the reading failed. See Analog-Reading for details.
 * | 65535 indica falha de leitura. Consulte Analog-Reading para ver os avisos.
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
    Serial.println(sensor.read());
    delay(500);
}
