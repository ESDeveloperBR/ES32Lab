/**
 * @brief Choose the sample count and filter with begin().
 * | Escolha a quantidade de amostras e o filtro com begin().
 *
 * Use one line at a time. For each read(), the ADC takes 1 to 64 samples.
 * | Use uma linha de cada vez. Para cada read(), o ADC coleta de 1 a 64 amostras.
 * ADC_MEAN averages all samples.
 * | ADC_MEAN calcula a média de todas as amostras.
 * ADC_TRIMMED skips one minimum and one maximum if there are at least three samples.
 * | ADC_TRIMMED descarta um mínimo e um máximo quando há pelo menos três amostras.
 * ADC_MEDIAN uses the middle value in sorted order, or the average of the middle pair.
 * | ADC_MEDIAN usa o valor central em ordem crescente ou a média dos dois centrais.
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
 * Hold POT1 still. Compare how much the numbers vary with each filter.
 * | Mantenha POT1 parado e compare quanto os números variam com cada filtro.
 * Keep 16 samples for a fair comparison. Then try changing only the sample count.
 * | Mantenha 16 amostras para comparar os filtros. Depois mude só a quantidade.
 * 65535 indicates a failed reading. | 65535 indica falha de leitura.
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
    // Keep just one begin() active. | Deixe apenas um begin() ativo.
    sensor.begin(16, ADC_MEAN);
    // sensor.begin(16, ADC_TRIMMED);
    // sensor.begin(16, ADC_MEDIAN);

    // Shortcuts | Atalhos
    // sensor.begin(16);  // 16 samples | 16 amostras, ADC_TRIMMED
    // sensor.begin();    // 8 samples | 8 amostras, ADC_TRIMMED
}

void loop() {
    Serial.println(sensor.read());
    delay(500);
}
