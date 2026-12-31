/**
 * ES32Lab | ES_PCF8574 0.9.2
 * Compare EX2 (position) and EX3 (continuous rotation) at 50 Hz.
 * | Compare EX2 (posição) e EX3 (rotação contínua) a 50 Hz.
 *
 * Signal test only. Use the onboard expander at 0x20 and a logic analyzer.
 * | Ensaio de sinais. Use o expansor da placa em 0x20 e um analisador lógico.
 * Disconnect all loads and the H-bridge before powering up. Never power
 * motors from the USB port or the expander.
 * | Antes de ligar a placa, desconecte as cargas e a ponte H. Não alimente
 * motores pela USB do computador nem pelas saídas do expansor.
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
ES_TimeInterval clockStep;
bool running = false;
uint8_t stepIndex = 0;

// Release both signals on completion or error. | Encerra os dois sinais.
void finishDemo(bool success) {
  running = false;
  if (expander.servoAttached(EX2) && !expander.servoDetach(EX2)) success = false;
  if (expander.servoAttached(EX3) && !expander.servoDetach(EX3)) success = false;
  if (success && expander.pwmErrorCount() == 0) {
    Serial.println("Fim do ensaio. EX2 e EX3 em LOW.");
  } else {
    Serial.println("Falha. Confira a montagem, o endereço I2C e as saídas.");
  }
}

void setup() {
  Serial.begin(115200);

  // EX2 waits for a position. EX3 starts at neutral.
  // | EX2 espera uma posição. EX3 inicia no neutro.
  if (!expander.servoBegin(EX2, 180) ||
      !expander.servoBegin(EX3, SERVO_CONTINUOUS) ||
      !expander.servoWrite(EX2, 90) ||
      !expander.servoSetSpeed(EX2, 40) ||
      !expander.servoSetSpeed(EX3, 40)) {
    finishDemo(false);
    return;
  }

  Serial.println("Início. EX2 em 90 graus e EX3 em neutro.");
  clockStep.resetMillis();
  running = true;
}

void loop() {
  if (!running) return;
  if (expander.pwmErrorCount()) {
    finishDemo(false);
    return;
  }

  // Wait for the programmed trajectory, then issue at most one step per second.
  // | Aguarda a trajetória calculada e avança no máximo uma etapa por segundo.
  if (expander.servoIsMoving(EX2) || !clockStep.intervalMillis(1000)) return;

  bool accepted = false;
  switch (stepIndex++) {
    case 0:
      // Use 40% on both channels. | Usa os 40% configurados nos dois canais.
      accepted = expander.servoWrite(EX2, 126) && expander.servoWrite(EX3, 1);
      break;
    case 1:
      // Override EX2 only once. Zero on EX3 requests the neutral pulse.
      // | Aplica 80% somente nesta ordem de EX2. Zero solicita neutro em EX3.
      accepted = expander.servoWrite(EX2, 54, 80) && expander.servoWrite(EX3, 0);
      break;
    case 2:
      // EX2 uses 40% again. EX3 runs in reverse at 80% for this command.
      // | EX2 volta a usar 40%. EX3 inverte a direção a 80% neste comando.
      accepted = expander.servoWrite(EX2, 90) && expander.servoWrite(EX3, -1, 80);
      break;
    case 3:
      // The saved speed is still 40%. | A velocidade configurada continua em 40%.
      accepted = expander.servoWrite(EX3, -1);
      break;
    case 4:
      // Keep the neutral signal for one second before detaching.
      // | Mantém o sinal neutro por um segundo antes de desligar os pulsos.
      accepted = expander.servoWrite(EX3, 0);
      break;
    default:
      finishDemo(true);
      return;
  }
  if (!accepted) {
    finishDemo(false);
    return;
  }

  // These are commands, not shaft measurements. | São comandos, sem sensor no eixo.
  Serial.printf("Etapa %u | EX3 %+d%% | pulso programado %u us\n",
                unsigned(stepIndex), int(expander.servoRead(EX3)),
                unsigned(expander.servoReadUs(EX3)));
}
