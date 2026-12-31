/**
 * @brief Set the same PWM signal on EX0 and EX1 with pwmWriteMask().
 * | Aplique o mesmo sinal PWM a EX0 e EX1 com pwmWriteMask().
 *
 * @warning Leave the EX pins free of loads, motors, LEDs and the H-bridge.
 * | ES32Lab. Bancada sem cargas, motores, LEDs ou ponte H nos pinos EX.
 *
 * @warning Install both libraries, even if you don't use the display.
 * | Instale as duas bibliotecas, mesmo que não use o display.
 *   - ES32Lab: https://github.com/ESDeveloperBR/ES32Lab
 *   - TFT_eSPI_ES32Lab: https://github.com/ESDeveloperBR/TFT_eSPI_ES32Lab
 *
 * @see Official documentation: https://github.com/ESDeveloperBR/ES32Lab/tree/main/src/ES_PCF8574#readme
 * | Documentação oficial: https://github.com/ESDeveloperBR/ES32Lab/tree/main/src/ES_PCF8574#readme
 *
 * @see Have any questions? Ask the ES32Lab AI assistant: https://ia.esdeveloper.com.br/
 * | Ficou com alguma dúvida? Pergunte à inteligência artificial da ES32Lab: https://ia.esdeveloper.com.br/
 *
 * @see Official board: https://www.esdeveloper.com.br
 * | Placa oficial disponível em: https://www.esdeveloper.com.br
 */
#include <Arduino.h>
#include <ES32Lab.h>

ES_PCF8574 expander(0x20);

void setup() {
  Serial.begin(115200);
  if (!expander.pwmBegin()) {
    Serial.println("Falha ao iniciar o PWM");
    return;
  }
  if (!expander.pwmWriteMask(0x03, 25, 20)) {
    Serial.println("Comando recusado");
    return;
  }
  delay(5000);
  const bool stopped = expander.pwmWriteMask(0x03, 0, 0);
  if (!stopped || expander.pwmErrorCount()) {
    Serial.println("Verifique o barramento e o nível das saídas");
  }
}

void loop() {
  delay(100);
}
