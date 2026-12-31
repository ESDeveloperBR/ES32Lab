/**
 * @brief Apply a two-point correction to POT1 and compare voltages from the same batch.
 * | Aplique um ajuste de dois pontos ao POT1 e compare as tensões do mesmo lote.
 *
 * Setup | Preparação
 * With power off, connect POT1 to P36 using the blue selector. Disconnect
 * all external signal sources from P36, including any DAC output.
 * | Com a placa desligada, coloque o seletor azul entre POT1 e P36 e retire
 * | sinais externos desse pino, inclusive a saída de um DAC.
 * Keep the camera disconnected when using P36.
 * | Mantenha a câmera desconectada ao usar P36.
 * Use Analog-CalibrationAssistant with a multimeter to collect both pairs. Replace both
 * fictitious pairs before setting applyCalibration to true.
 * | Use Analog-CalibrationAssistant com um multímetro para obter os dois pares. Substitua
 * | os dois pares fictícios antes de colocar applyCalibration em true.
 * Without a meter, keep applyCalibration set to false. The sketch uses the
 * chip's factory calibration data when available.
 * | Sem instrumento, deixe applyCalibration em false. A leitura já usa os
 * | dados de fábrica do chip quando disponíveis.
 *
 * What to observe | O que observar
 * Open Serial Monitor at 115200 baud. With the adjustment enabled, turn
 * POT1 to an intermediate position and compare the final reading to the meter.
 * | Abra o Monitor Serial em 115200 baud. Com o ajuste ativo, gire POT1 para
 * | uma posição intermediária e compare a leitura final com a do multímetro.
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
ES_TimeInterval printTimer;
bool ready = false;

// These pairs are FICTITIOUS. Replace both before enabling calibration.
// | Estes pares são FICTÍCIOS. Substitua ambos antes de ativar a calibração.
// With the signal stable, pair the ESP32 reading with the multimeter reading in mV.
// | Com o sinal estável, anote primeiro a leitura do ESP32 e depois a do multímetro, em mV.
constexpr bool applyCalibration = false;
constexpr ES_Analog::Point lowPoint  = {410, 400};
constexpr ES_Analog::Point highPoint = {2225, 2200};

void setup() {
    Serial.begin(115200);
    Serial.println(ES32LAB_VERSION);
    ready = sensor.begin(16);
    if (!ready) {
        Serial.println("Falha ao iniciar o ADC1.");
        return;
    }

    Serial.println(sensor.usesFactoryCalibration()
                       ? "Calibração de fábrica presente."
                       : "Referência nominal de 1100 mV.");

    // The class checks the order and copies both points.
    // | A classe verifica a ordem dos valores e copia os dois pontos.
    if (applyCalibration && !sensor.setCalibration(lowPoint, highPoint)) {
        Serial.println("Pontos inválidos. Ajuste extra desativado.");
    }
    Serial.println(sensor.hasCalibration() ? "Ajuste extra ativo." : "Sem ajuste extra.");
}

void loop() {
    if (!ready || !printTimer.intervalMillis(350)) return;
    const ES_Analog::Reading reading = sensor.readDetails();

    // Both fields come from a single acquisition.
    // | Os dois valores vêm de uma única aquisição.
    if (reading.inRange()) {
        Serial.printf("Original %u mV   Final %u mV\n",
                      unsigned(reading.factoryMilliVolts), unsigned(reading.milliVolts));
    } else if (reading.flags & ES_Analog::OUTSIDE_CAL) {
        Serial.println("Fora da curva. Posicione POT1 entre os dois pontos de ajuste.");
    } else {
        Serial.printf("Verifique a entrada. Avisos 0x%02X\n", unsigned(reading.flags));
    }
}
