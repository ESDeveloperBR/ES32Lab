/**
 * @brief Use a multimeter and Serial Monitor to capture two calibration points for POT1.
 * | Obtenha dois pontos de calibração do POT1 com um multímetro e o Monitor Serial.
 *
 * Setup | Preparação
 * For a first reading without a meter, open Analog-Basic.
 * | Para uma primeira leitura sem multímetro, abra Analog-Basic.
 * 1. Power off the ES32Lab. Connect POT1 to P36 with the blue selector.
 *    Leave the DAC, camera and any other source disconnected from this pin.
 * | 1. Desligue a ES32Lab. Ligue POT1 a P36 pelo seletor azul, sem DAC,
 * |    câmera ou outra fonte no pino.
 * @warning Set the meter to DC voltage. Connect COM to board GND and
 * VΩ to P36. Never use the current jack for this measurement.
 * | Use o multímetro em tensão contínua. Conecte COM ao GND da placa
 * | e VΩ ao sinal P36. Não use o borne de corrente nesta medição.
 * 2. Power on the board. Open Serial Monitor at 115200 baud and select Newline.
 * | 2. Ligue a placa. Abra o Monitor Serial em 115200 baud e selecione "Nova linha".
 * 3. Set POT1 near 0.4 V. Wait for a stable reading and enter the actual
 *    value in millivolts. For a meter reading of 0.398 V, enter 398.
 * | 3. Posicione POT1 perto de 0,4 V. Espere estabilizar e digite o valor
 * |    realmente medido em milivolts. Se o visor indicar 0,398 V, digite 398.
 * 4. Repeat near 2.2 V. Keep the potentiometer still during each capture.
 * | 4. Repita perto de 2,2 V. Não mova o potenciômetro durante cada captura.
 *
 * What to observe | O que observar
 * 5. Check at least two intermediate positions. Copy the printed pairs
 *    into Analog-TwoPointCalibration, then set applyCalibration to true.
 * | 5. Confira em pelo menos duas posições intermediárias. O assistente
 * |    imprime os pares para copiar no exemplo Analog-TwoPointCalibration.
 * |    Depois de substituir os dois pares, defina applyCalibration como true.
 * The adjustment is stored in RAM and is lost on reset. Send R to start over.
 * | O ajuste fica na RAM e desaparece ao reiniciar. Digite R para recomeçar.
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
ES_Analog::Point lowPoint;
ES_TimeInterval printTimer;
bool ready = false;
bool hasLowPoint = false;

void restartCalibration() {
    sensor.clearCalibration();
    hasLowPoint = false;
    Serial.println("Ajuste POT1 perto de 0,4 V. Envie a medida real em mV.");
}

// Take the median of nine captures to reduce the influence of an isolated reading.
// | Use a mediana de nove capturas para reduzir a influência de uma leitura isolada.
// The temporary array only uses stack space during calibration.
// | O vetor temporário só ocupa espaço na pilha durante a calibração.
bool captureMedian(uint16_t referenceMv, ES_Analog::Point &point) {
    uint16_t values[9];
    for (int i = 0; i < 9; ++i) {
        ES_Analog::Point sample;
        if (!sensor.capturePoint(referenceMv, sample)) return false;

        // Insert in ascending order. The fifth value is the median.
        // | Insira em ordem crescente. O quinto valor é a mediana.
        int j = i;
        while (j > 0 && values[j - 1] > sample.measuredMv) {
            values[j] = values[j - 1];
            --j;
        }
        values[j] = sample.measuredMv;
    }
    point = {values[4], referenceMv};
    return true;
}

void recordPoint(uint16_t referenceMv) {
    if (sensor.hasCalibration()) {
        Serial.println("Ajuste já ativo. Envie R para reiniciar.");
        return;
    }

    ES_Analog::Point point;
    if (!captureMedian(referenceMv, point)) {
        Serial.println("Captura rejeitada. Confira a entrada e envie novamente.");
        return;
    }

    if (!hasLowPoint) {
        lowPoint = point;
        hasLowPoint = true;
        Serial.printf("Primeiro par {%u, %u}\n", unsigned(lowPoint.measuredMv),
                      unsigned(lowPoint.referenceMv));
        Serial.println("Ajuste POT1 perto de 2,2 V. Envie a medida real em mV.");
        return;
    }

    // Both values must exceed the corresponding values of the first point.
    // | Os dois valores devem ser maiores que os respectivos valores do primeiro ponto.
    const ES_Analog::Point highPoint = point;
    if (!sensor.setCalibration(lowPoint, highPoint)) {
        Serial.println("Segundo ponto inválido. Suba a tensão e tente novamente.");
        return;
    }
    Serial.println("Ajuste ativo. Substitua os dois pares em Analog-TwoPointCalibration por estas linhas.");
    Serial.printf("constexpr ES_Analog::Point lowPoint = {%u, %u};\n",
                  unsigned(lowPoint.measuredMv), unsigned(lowPoint.referenceMv));
    Serial.printf("constexpr ES_Analog::Point highPoint = {%u, %u};\n",
                  unsigned(highPoint.measuredMv), unsigned(highPoint.referenceMv));
    Serial.println("No exemplo de destino, defina applyCalibration = true e grave novamente.");
    Serial.println("Confira valores intermediários. Envie R para recomeçar.");
}

// Read one command per line. Reject decimals, signs and units to avoid confusing V with mV.
// | Leia um comando por linha. Rejeite decimais, sinais e unidades para evitar confundir V com mV.
void readCommand(char c) {
    static uint16_t number = 0;
    static uint8_t digits = 0;
    static bool invalid = false;
    static bool reset = false;
    if (c == '\n' || c == '\r') {
        if (invalid || (digits && (number < 150 || number > 2450))) {
            Serial.println("Use um inteiro de 150 a 2450 mV ou R.");
        } else if (reset) {
            restartCalibration();
        } else if (digits) {
            recordPoint(number);
        }
        number = 0;
        digits = 0;
        invalid = reset = false;
    } else if (!digits && !reset && (c == 'r' || c == 'R')) {
        reset = true;
    } else if (!reset && c >= '0' && c <= '9' && digits < 4) {
        number = number * 10 + (c - '0');
        ++digits;
    } else {
        invalid = true;
    }
}

void setup() {
    Serial.begin(115200);
    Serial.println(ES32LAB_VERSION);
    ready = sensor.begin(16);
    if (ready) restartCalibration();
    else Serial.println("Falha ao iniciar o ADC1.");
}

void loop() {
    if (!ready) return;
    while (Serial.available()) readCommand(char(Serial.read()));

    // --- Check intermediate voltages | Confira as tensões intermediárias ---
    if (sensor.hasCalibration() && printTimer.intervalMillis(500)) {
        const ES_Analog::Reading reading = sensor.readDetails();
        if (reading.inRange()) {
            Serial.printf("Original %u mV   Final %u mV\n",
                          unsigned(reading.factoryMilliVolts), unsigned(reading.milliVolts));
        } else {
            Serial.printf("Confira o sinal e a faixa. Avisos 0x%02X\n", unsigned(reading.flags));
        }
    }
}
