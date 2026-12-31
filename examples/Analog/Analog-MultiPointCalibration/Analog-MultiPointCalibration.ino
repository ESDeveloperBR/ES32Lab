/**
 * @brief Use a table of reference measurements to correct the voltage at P35.
 * | Use uma tabela de medidas de referência para corrigir a leitura de tensão em P35.
 *
 * Setup | Preparação
 * Use P35 on the ANALOG header with the camera disconnected. With all
 * power off, connect an adjustable DC reference to P35 and common GND.
 * | Use P35 no conector ANALOG, sem câmera. Com tudo desligado, conecte
 * | uma fonte de referência DC ajustável a P35 e ao GND comum.
 * @warning Measure between P35 and the same GND using a multimeter.
 * Use signals from 0.2 to 2.4 V. Never apply 5 V to the input.
 * An unconnected input can float.
 * | Meça com o multímetro entre P35 e esse mesmo GND. Use sinais de 0,2
 * | a 2,4 V. Nunca aplique 5 V à entrada. Uma entrada sem sinal conectado
 * | pode flutuar.
 * Set the meter to DC voltage. Connect COM to GND and VΩ to P35.
 * Never use the current jack for this measurement.
 * | Selecione tensão contínua no multímetro. Ligue COM ao GND e VΩ a P35.
 * | Não use o borne de corrente nesta medição.
 * 1. Keep useCurve set to false. Open Serial Monitor at 115200 baud.
 * | 1. Deixe useCurve em false. Abra o Monitor Serial a 115200 baud.
 * 2. At each stable level, record the original ESP32 and meter readings in mV.
 *    Check several batches before choosing a representative value.
 * | 2. Em cada patamar estável, anote a leitura original do ESP32 e a do multímetro
 * |    em mV. Observe vários lotes para escolher um valor representativo.
 * 3. Replace ALL fictitious pairs. Keep both columns strictly increasing.
 *    Set useCurve to true and upload the sketch again.
 * | 3. Substitua TODOS os pares fictícios. Mantenha as duas colunas em ordem
 * |    estritamente crescente. Ative useCurve e grave novamente.
 *
 * What to observe | O que observar
 * 4. Check intermediate voltages that you did not include in the table.
 *    Repeat the procedure if you change the board or pin.
 * | 4. Confira a saída em tensões intermediárias que não usou para montar a tabela.
 * |    Repita o procedimento ao trocar de placa ou de pino.
 * The class interpolates between adjacent points. Beyond the table limits,
 * it sets OUTSIDE_CAL and does not extrapolate the voltage.
 * | A classe interpola entre os pontos vizinhos. Fora da tabela ela sinaliza
 * | OUTSIDE_CAL e não extrapola a tensão.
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

ES_Analog sensor(P35);
ES_TimeInterval printTimer;
bool ready = false;

// These values are FICTITIOUS. Leave the curve disabled until you replace them all.
// | Os valores são FICTÍCIOS. Deixe a curva desativada até substituir todos eles.
// The class retains a pointer to the table. Keep the table available throughout use.
// | A classe guarda um ponteiro para a tabela. Mantenha a tabela disponível durante todo o uso.
constexpr bool useCurve = false;
static const ES_Analog::Point points[] = {
    // ESP32 reading, meter reading (mV) | Leitura do ESP32, leitura do multímetro (mV)
    {  312,  300 },
    {  798,  800 },
    { 1293, 1300 },
    { 1809, 1800 },
    { 2294, 2300 }
};

void setup() {
    Serial.begin(115200);
    Serial.println(ES32LAB_VERSION);
    ready = sensor.begin(16);
    if (!ready) {
        Serial.println("Falha ao iniciar o ADC1 em P35.");
        return;
    }

    if (useCurve) {
        const size_t count = sizeof(points) / sizeof(points[0]);
        ready = sensor.setCalibration(points, count);
        if (!ready) {
            Serial.println("Tabela inválida. Verifique os pares e a ordem das colunas.");
            return;
        }
        Serial.println("Curva multiponto ativa. Compare com o multímetro.");
    } else {
        Serial.println("Curva desativada. Registre os valores originais do ESP32 e do multímetro.");
    }
}

void loop() {
    if (!ready || !printTimer.intervalMillis(350)) return;
    const ES_Analog::Reading reading = sensor.readDetails();

    // Only compare stable signals within the ADC range. The table may be narrower.
    // | Compare sinais estáveis dentro da faixa do ADC. A tabela pode cobrir uma faixa menor.
    const uint8_t limits = ES_Analog::LOW_RANGE | ES_Analog::HIGH_RANGE | ES_Analog::CLIPPED;
    if (reading.factoryMilliVolts == ES_Analog::INVALID || (reading.flags & limits)) {
        Serial.printf("Descarte este lote. Avisos 0x%02X\n", unsigned(reading.flags));
        return;
    }

    Serial.printf("P35   original=%u mV", unsigned(reading.factoryMilliVolts));
    if (!useCurve) {
        Serial.println();
    } else if (reading.flags & ES_Analog::OUTSIDE_CAL) {
        Serial.println("   Fora do intervalo da tabela.");
    } else if (reading.inRange()) {
        Serial.printf("   ajustada=%u mV\n", unsigned(reading.milliVolts));
    } else {
        Serial.printf("   Verifique a curva. Avisos 0x%02X\n", unsigned(reading.flags));
    }
}
