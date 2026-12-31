/**
 * @brief Use poll() to take 16 ADC1 samples about 500 µs apart without blocking the loop.
 * | Use poll() para coletar 16 amostras do ADC1 com intervalos de cerca de 500 µs.
 *
 * Setup | Preparação
 * With power off, bridge POT1 and P36 on the blue POT1/P36/LDR selector.
 * Remove external wires from P36 and disconnect the camera if installed.
 * | Com a ES32Lab desligada, ligue POT1 a P36 no seletor azul POT1/P36/LDR.
 * | Deixe P36 sem fios externos e retire a câmera, se estiver instalada.
 * P36 uses ADC1 on the original ESP32. This example suits slow signals.
 * | P36 usa o ADC1 do ESP32 clássico. Este exemplo serve para sinais lentos.
 * This sketch works offline and leaves the radio unchanged. You can use
 * the same sampling loop in a project that already has a Wi-Fi connection.
 * | Este exemplo funciona sem rede e mantém o rádio como está. Você pode
 * | incorporar o mesmo trecho ao loop de um projeto já conectado.
 *
 * What to observe | O que observar
 * Turn POT1 slowly and watch the readings in Serial Monitor at 115200 baud.
 * | Gire POT1 lentamente e observe o Monitor Serial a 115200 baud.
 * To study radio activity in a connected project, hold POT1 still and
 * compare the spread of readings during idle periods and real transmissions.
 * | Para estudar o efeito do rádio em um projeto conectado, mantenha POT1
 * | imóvel e compare a amplitude em repouso e durante transmissões reais.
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
ES_Analog::Batch batch; // One accumulator per input | Um acumulador por entrada
ES_Analog::Reading reading;
ES_TimeInterval sampleTimer;
ES_TimeInterval printTimer;
bool ready = false;

void setup() {
    Serial.begin(115200);
    Serial.println(ES32LAB_VERSION);
    ready = sensor.begin(16, ADC_TRIMMED);
    if (!ready) Serial.println("Falha ao iniciar o ADC1 em P36.");
}

void printReading() {
    if (reading.raw == ES_Analog::INVALID) {
        Serial.println("Falha na aquisição.");
        return;
    }

    // The span uses all 16 samples, including the two extremes removed by the filter.
    // | A amplitude usa as 16 amostras, inclusive os dois extremos removidos pelo filtro.
    Serial.printf("P36   ADC=%u   amplitude=%u   ",
                  unsigned(reading.raw), unsigned(reading.maxRaw - reading.minRaw));
    if (reading.inRange()) {
        Serial.printf("%u mV\n", unsigned(reading.milliVolts));
    } else {
        Serial.printf("Verifique a entrada. Avisos 0x%02X\n", unsigned(reading.flags));
    }
}

void loop() {
    // Each call takes one sample. Other tasks can extend the nominal 7.5 ms span.
    // | Cada chamada coleta uma amostra. Outras tarefas podem alongar os 15 intervalos
    // | de 500 µs, que somam 7,5 ms entre a primeira e a última amostra.
    if (ready && sampleTimer.intervalMicros(500)) {
        // Limit printing only. Keep sampling even when no report is due.
        // | Limite apenas a impressão. Continue coletando mesmo entre relatórios.
        if (sensor.poll(batch, reading) && printTimer.intervalMillis(250)) {
            printReading();
        }
    }

    // Run other short tasks here, including communication.
    // | Execute aqui outras tarefas curtas, inclusive as de comunicação.
}
