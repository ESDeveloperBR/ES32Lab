/**
 * Author: Eder Joao Santini
 * email: esdeveloperbr@gmail.com
 *
 * Example of using the ES_TFT class
 * - Basic commands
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
  display.setRotation(3);           // Rotação da tela
  display.fillScreen(TFT_BLUE);     // Fundo da tela
  display.setTextColor(TFT_WHITE);  // Cor do texto
  display.setCursor(10, 30);        // Posição do cursor
  display.println("ES32Lab");       // Imprime e pula para a próxima linha
  display.print("Version: ");       // Imprime no display e não pula para uma nova linha
  display.println(ES32LAB_VERSION); // Imprime e pula para a próxima linha
  
  delay(4000);
  display.fillScreen(TFT_YELLOW);   // Fundo da tela
  display.setTextColor(TFT_RED);// Cor do texto
  display.setCursor(0, 0);        // Posição do cursor
}

// ********************************************************************************************************
// <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< LOOP >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
// ********************************************************************************************************
void loop() {
  display.println("Hello World");
  delay(2000);
}