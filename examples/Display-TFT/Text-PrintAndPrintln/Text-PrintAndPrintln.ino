/**
 * Author: Eder Joao Santini
 * email: esdeveloperbr@gmail.com
 *
 * Example of using the CLASS ES_TFT
 * - Print and println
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
    display.fillScreen(TFT_BLACK);
    display.setCursor(0, 0);
    display.print("Height: " + String(display.height()));
    display.println(" x Width: " + String(display.width()));
}

// ********************************************************************************************************
// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< LOOP >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
// ********************************************************************************************************
void loop() {

    display.print("Text 1 ");
    display.println("Text 2 ");
    delay(3000);
}