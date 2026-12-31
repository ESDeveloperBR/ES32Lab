/**
 * @brief Use readDetails() to get the count, voltage and warnings together.
 * | Use readDetails() para obter contagem, tensão e avisos na mesma leitura.
 * inRange() checks the original voltage range and warns about clipped samples.
 * | inRange() confere a faixa da tensão original e se houve recorte de amostras.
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
 * Turn POT1 toward each end. The ADC count may still change after the
 * voltage leaves the recommended range. Check the flags in the local manual.
 * | Gire POT1 até os extremos. A contagem pode continuar mudando mesmo fora
 * | da faixa recomendada. Consulte o significado dos avisos no manual local.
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
    ES_Analog::Reading reading = sensor.readDetails();

    if (reading.raw == ES_Analog::INVALID) {
        Serial.println("Falha na leitura.");
    } else {
        Serial.print("ADC = ");
        Serial.println(reading.raw);

        if (reading.inRange()) {
            Serial.print("Tensão = ");
            Serial.print(reading.milliVolts);
            Serial.println(" mV");
        } else {
            Serial.print("Confira a entrada. Avisos 0x");
            Serial.println(reading.flags, HEX);
        }
    }

    delay(500);
}
