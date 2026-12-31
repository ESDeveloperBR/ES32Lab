/**
 * Author: Eder Joao Santini
 * email: esdeveloperbr@gmail.com
 *
 * Example of using the CLASS ES_TFT
 * - loadFontArray commands
 *
 * @warning Install both libraries, even if you don't use the display.
 * | Instale as duas bibliotecas, mesmo que não use o display.
 *   - ES32Lab: https://github.com/ESDeveloperBR/ES32Lab
 *   - TFT_eSPI_ES32Lab: https://github.com/ESDeveloperBR/TFT_eSPI_ES32Lab
 *
 * @see Official documentation: https://github.com/ESDeveloperBR/ES32Lab/tree/main/src/ES_TFT#readme
 * | Documentação oficial: https://github.com/ESDeveloperBR/ES32Lab/tree/main/src/ES_TFT#readme
 *
 * @see Have any questions? Ask the ES32Lab AI assistant: https://ia.esdeveloper.com.br/
 * | Ficou com alguma dúvida? Pergunte à inteligência artificial da ES32Lab: https://ia.esdeveloper.com.br/
 *
 * @see Official board: https://www.esdeveloper.com.br
 * | Placa oficial disponível em: https://www.esdeveloper.com.br
 */
#include <Arduino.h>
#include <ES32Lab.h>

#include <FontsArray/Final_Frontier_28.h>
#include <FontsArray/Latin_Hiragana_24.h>
#include <FontsArray/NotoSansBold15.h>
#include <FontsArray/NotoSansBold36.h>
#include <FontsArray/NotoSansMonoSCB20.h>
#include <FontsArray/Unicode_Test_72.h>

ES_TFT display;
// ********************************************************************************************************
// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< SETUP >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
// ********************************************************************************************************
void setup() {
    display.begin();
    display.setRotation(3);           // Screen rotation
    display.fillScreen(TFT_BLUE);     // Fill Screen
    display.setTextColor(TFT_WHITE);
    display.setCursor(10, 30);
    display.println("ES_TFT Version");
    display.println(ES_TFT_VERSION);  // Print the version of the ES_TFT class
  
    delay(5000);
}

// ********************************************************************************************************
// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< LOOP >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
// ********************************************************************************************************
void loop() {
    display.fillScreen(TFT_BLACK);
    display.setCursor(0, 0);
    display.loadFont(Final_Frontier_28);
    display.println("Final_Frontier_28");
    delay(3000);

    display.fillScreen(TFT_BLACK);
    display.setCursor(0, 0);
    display.loadFont(Latin_Hiragana_24);
    display.println("Latin_Hiragana_24");
    delay(3000);
    
    display.fillScreen(TFT_BLACK);
    display.setCursor(0, 0);
    display.loadFont(NotoSansBold15);
    display.println("NotoSansBold15");
    delay(3000);

    display.fillScreen(TFT_BLACK);
    display.setCursor(0, 0);
    display.loadFont(NotoSansBold36);
    display.println("NotoSansBold36");
    delay(3000);

    display.fillScreen(TFT_BLACK);
    display.setCursor(0, 0);
    display.loadFont(NotoSansMonoSCB20);
    display.println("NotoSansMonoSCB20");
    delay(3000);

    display.fillScreen(TFT_BLACK);
    display.setCursor(0, 0);
    display.loadFont(Unicode_Test_72);
    display.println("Unicode_Test_72");
    delay(3000);
}