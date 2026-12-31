/**
 * @brief Monitor both potentiometers and their ADC warnings on the 160 x 128 TFT.
 * | Monitore os dois potenciômetros e os avisos do ADC no TFT de 160 x 128 pixels.
 *
 * Setup | Preparação
 * Power off the ES32Lab before installing the display or moving jumpers.
 * | Desligue a ES32Lab antes de encaixar o display e ajustar os jumpers.
 * Use the blue selectors to connect POT1 to P36 and POT2 to P39.
 * | Ligue POT1 a P36 e POT2 a P39 nos dois seletores azuis.
 * Keep the red 3V3/BLK jumper in place. Leave the camera disconnected
 * and remove all external wires from P36 and P39.
 * | Mantenha o jumper vermelho 3V3/BLK instalado. Deixe P36 e P39 sem
 * | fios externos e não use a câmera durante o teste.
 *
 * What to observe | O que observar
 * Turn one potentiometer at a time. Each row shows the filtered ADC count
 * and hexadecimal status flags. The larger text shows the voltage or main warning.
 * | Gire um potenciômetro por vez. Cada linha mostra a contagem filtrada
 * | e os avisos em hexadecimal. O texto maior indica a tensão ou o aviso principal.
 * 0x02 and 0x04 mean below and above range. 0x08 means at least one sample
 * reached 0 or 4095. 0x20 indicates the nominal reference. Flags may combine.
 * | 0x02 e 0x04 indicam faixa baixa e alta. 0x08 indica ao menos uma amostra
 * | em 0 ou 4095. 0x20 indica o uso da referência nominal. Os avisos podem
 * | aparecer combinados.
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

ES_TFT display;
ES_Analog pot1(P_POT1);
ES_Analog pot2(P_POT2);
ES_TimeInterval refreshTimer;
bool ready = false;
ES_Analog::Reading previous[2];
bool displayed[2] = {false, false};

void showReading(int channel, int y, const ES_Analog::Reading &reading) {
    // Redraw only when the visible values change.
    // | Atualize a linha somente quando os valores exibidos mudarem.
    const ES_Analog::Reading &last = previous[channel];
    if (displayed[channel] && last.raw == reading.raw &&
        last.flags == reading.flags && last.milliVolts == reading.milliVolts) {
        return;
    }
    previous[channel] = reading;
    displayed[channel] = true;

    // With fixed-width font 1, spaces on an opaque background erase the old digits.
    // | Na fonte 1 de largura fixa, os espaços com fundo opaco apagam os dígitos anteriores.
    char text[28];
    display.setTextSize(1);
    display.setTextColor(TFT_WHITE, TFT_BLACK);
    display.setCursor(5, y);
    if (reading.raw == ES_Analog::INVALID) {
        snprintf(text, sizeof(text), "ADC ----   avisos 0x%02X", unsigned(reading.flags));
    } else {
        snprintf(text, sizeof(text), "ADC %4u   avisos 0x%02X", unsigned(reading.raw), unsigned(reading.flags));
    }
    display.print(text);

    // Select the voltage or the main warning for this channel.
    // | Selecione a tensão ou o aviso principal deste canal.
    const bool inRange = reading.inRange();
    const char *status = "Erro no ADC";
    if (inRange) {
        snprintf(text, sizeof(text), "%4u mV", unsigned(reading.milliVolts));
        status = text;
    } else if (reading.flags & ES_Analog::CLIPPED) {
        status = "No limite";
    } else if (reading.flags & ES_Analog::LOW_RANGE) {
        status = "< 150 mV";
    } else if (reading.flags & ES_Analog::HIGH_RANGE) {
        status = "> 2450 mV";
    }

    // Twelve characters at 12 pixels each fit on the 160-pixel display.
    // | Doze caracteres de 12 pixels cabem na largura de 160 pixels do display.
    char line[13];
    snprintf(line, sizeof(line), "%-12.12s", status);
    display.setTextSize(2);
    display.setTextColor(inRange ? TFT_GREEN : TFT_YELLOW, TFT_BLACK);
    display.setCursor(5, y + 14);
    display.print(line);
}

void setup() {
    Serial.begin(115200);
    Serial.println(ES32LAB_VERSION);
    display.init();
    display.setRotation(3);
    display.fillScreen(TFT_BLACK);
    ready = pot1.begin() && pot2.begin();
    if (!ready) {
        Serial.println("Falha ao iniciar o ADC1.");
        display.setTextColor(TFT_RED, TFT_BLACK);
        display.drawCentreScreenString("Falha no ADC1", 54, 2);
        return;
    }
    display.setTextColor(TFT_CYAN, TFT_BLACK);
    display.drawString("POT1  /  P36", 5, 3, 2);
    display.drawFastHLine(5, 63, 150, TFT_DARKGREY);
    display.drawString("POT2  /  P39", 5, 67, 2);
}

void loop() {
    if (!ready || !refreshTimer.intervalMillis(150)) return;

    // Finish both readings before sending data to the display.
    // | Termine as duas leituras antes de enviar os dados ao display.
    const ES_Analog::Reading first = pot1.readDetails();
    const ES_Analog::Reading second = pot2.readDetails();
    showReading(0, 23, first);
    showReading(1, 87, second);
}
