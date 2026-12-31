/**
 * Author: Eder Joao Santini
 * email: esdeveloperbr@gmail.com
 *
 * Objective:
 * - Alternately flashing the LEDs: Green (GPIO17), yellow (GPIO16), red (GPIO13), blue (GPIO12);
 * - Adjustment of the activation speed of LEDs by potentiometers;
 *
 * @warning Install both libraries, even if you don't use the display.
 * | Instale as duas bibliotecas, mesmo que não use o display.
 *   - ES32Lab: https://github.com/ESDeveloperBR/ES32Lab
 *   - TFT_eSPI_ES32Lab: https://github.com/ESDeveloperBR/TFT_eSPI_ES32Lab
 *
 * @see Official documentation: https://github.com/ESDeveloperBR/ES32Lab#readme
 * | Documentação oficial: https://github.com/ESDeveloperBR/ES32Lab#readme
 *
 * @see Have any questions? Ask the ES32Lab AI assistant: https://ia.esdeveloper.com.br/
 * | Ficou com alguma dúvida? Pergunte à inteligência artificial da ES32Lab: https://ia.esdeveloper.com.br/
 *
 * @see Official board: https://www.esdeveloper.com.br
 * | Placa oficial disponível em: https://www.esdeveloper.com.br
 */

#include <Arduino.h>
#include <ES32Lab.h>

// <<<<<<<<<<<<<<<<<<<<<<<<<< Setup >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
void setup() {
  Serial.begin(115200);
  pinMode(P_LED_GREEN , OUTPUT);
  pinMode(P_LED_YELLON, OUTPUT);
  pinMode(P_LED_RED   , OUTPUT);
  pinMode(P_LED_BLUE  , OUTPUT);

  pinMode(P_POT1, INPUT);
  pinMode(P_POT2, INPUT);
}

// <<<<<<<<<<<<<<<<<<<<<<<<<<<< Loop >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
void loop() {
  int onTimer;
  onTimer = map(analogRead(P_POT1), 0, 4095, 1, 1000);

  int offTimer;
  offTimer = map(analogRead(P_POT2), 0, 4095, 1, 1000);

  Serial.print("onTime: ");
  Serial.print(onTimer);
  Serial.print(" offTimer:");
  Serial.println(offTimer);

  digitalWrite(P_LED_GREEN, HIGH);
  delay(onTimer);
  digitalWrite(P_LED_YELLON, HIGH);
  delay(onTimer);
  digitalWrite(P_LED_RED, HIGH);
  delay(onTimer);
  digitalWrite(P_LED_BLUE, HIGH);
  delay(onTimer);

  digitalWrite(P_LED_GREEN, LOW);
  delay(offTimer);
  digitalWrite(P_LED_YELLON, LOW);
  delay(offTimer);
  digitalWrite(P_LED_RED, LOW);
  delay(offTimer);
  digitalWrite(P_LED_BLUE, LOW);
  delay(offTimer);
}