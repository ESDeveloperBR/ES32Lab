/**
 * @brief Example - Calibrate the sticks and swap B1 and B2
 * | Exemplo - Calibre os analógicos e troque B1 e B2
 *
 * Open the Serial Monitor at 115200 baud. Connect a PS4 or a MOCUTE-032 in GAME mode.
 * Release the sticks and send c. Wait a moment, send m and move each stick in a full
 * circle along the edge. Send a to apply. Compare the raw and adjusted readings.
 * Send t to swap B1 and B2, then press each button to check its new assignment.
 *
 * | Abra o monitor serial a 115200 bit/s. Conecte um PS4 ou um MOCUTE-032 em GAME.
 * Solte os analógicos e envie c. Aguarde um instante, envie m e faça um círculo completo
 * com cada analógico até a borda. Envie a para aplicar. Compare os valores brutos e ajustados.
 * Envie t para trocar B1 e B2 e pressione cada botão para conferir a nova função.
 *
 * @warning Only s saves the current settings for this controller, including the button map.
 * The library loads them on reconnection. Sending d restores defaults in RAM only.
 * | Apenas s salva o ajuste atual deste controle, incluindo o mapa de botões.
 * A biblioteca recupera o ajuste ao reconectar. O comando d volta ao padrão só na RAM.
 *
 * @note Local manual | Manual local: src/ES_Joystick/README.md
 *
 * @warning Install both libraries, even if you don't use the display.
 * | Instale as duas bibliotecas, mesmo que não use o display.
 *   - ES32Lab: https://github.com/ESDeveloperBR/ES32Lab
 *   - TFT_eSPI_ES32Lab: https://github.com/ESDeveloperBR/TFT_eSPI_ES32Lab
 *
 * @see Official documentation: https://github.com/ESDeveloperBR/ES32Lab/tree/main/src/ES_Joystick#readme
 * | Documentação oficial: https://github.com/ESDeveloperBR/ES32Lab/tree/main/src/ES_Joystick#readme
 *
 * @see Have any questions? Ask the ES32Lab AI assistant: https://ia.esdeveloper.com.br/
 * | Ficou com alguma dúvida? Pergunte à inteligência artificial da ES32Lab: https://ia.esdeveloper.com.br/
 *
 * @see Official board: https://www.esdeveloper.com.br
 * | Placa oficial disponível em: https://www.esdeveloper.com.br
 */

#include <Arduino.h>
#include <ES32Lab.h>     // Timer | Temporizador

ES_Joystick joystick;
ES_Joystick::CalibrationSampler sampler;
ES_TimeInterval printTimer;
enum class Step { Idle, Center, Range };
Step step = Step::Idle;

void resetSamples() {
    sampler.reset();
    step = Step::Idle;
}

bool hasSticks(const ES_Joystick& pad) {
    if (!pad.rawAxes().count) return false;
    return pad.model() == ES_Joystick::Model::PS4 ||
           (pad.model() == ES_Joystick::Model::MINI && pad.mode() == ES_Joystick::Mode::GAME);
}

// Keep every report, even between prints | Aproveita cada relatório entre as impressões
void onInput(const ES_Joystick& pad, ES_Joystick::BatchEvent event) {
    if (event == ES_Joystick::BatchEvent::SESSION) {
        resetSamples(); // Never mix controllers | Nunca mistura controles
        Serial.println(pad.status());
        return;
    }
    if (pad.justPressed(ES_Joystick::BUTTON1)) Serial.println("B1");
    if (pad.justPressed(ES_Joystick::BUTTON2)) Serial.println("B2");

    if (!hasSticks(pad)) {
        if (step != Step::Idle) {
            resetSamples(); // The Mini switched to KEY | O Mini passou para KEY
            Serial.println("Coleta cancelada. Volte a GAME e reinicie com c.");
        }
        return;
    }
    if (step == Step::Center && !sampler.addCenter(pad.rawAxes())) {
        resetSamples();
        Serial.println("Repouso inválido. Solte os analógicos e reinicie com c.");
    }
    if (step == Step::Range && !sampler.addRange(pad.rawAxes())) {
        resetSamples();
        Serial.println("Amostra inválida. Reinicie com c.");
    }
}

// Send one letter at a time | Envie uma letra por vez
void readCommand() {
    if (!Serial.available()) return;
    const int command = Serial.read();
    if (command == '\r' || command == '\n') return;
    if (!joystick.connected()) {
        Serial.println(joystick.status());
        return;
    }
    if (joystick.model() == ES_Joystick::Model::TCQI) {
        Serial.println("TCQI digital. Use um PS4 ou um MOCUTE-032 para este exemplo.");
        return;
    }

    // Keep the current button map when calibrating | Preserva o mapa de botões ao calibrar
    ES_Joystick::Calibration settings = joystick.calibration();
    if (command == 'd') {
        resetSamples();
        joystick.resetCalibration();
        Serial.println("Padrão na RAM. O ajuste salvo continua intacto.");
    } else if (command == 't') {
        if (settings.swapButtons(1, 2) && joystick.setCalibration(settings)) {
            Serial.println("B1 e B2 trocados na RAM. Pressione os botões para testar.");
        } else {
            Serial.println("Falha ao trocar os botões.");
        }
    } else if (command == 's') {
        if (step != Step::Idle) {
            Serial.println("Termine a coleta com a antes de salvar.");
            return;
        }
        Serial.println(joystick.saveCalibration() ? "Ajuste salvo para este controle."
                                                  : "Falha ao salvar o ajuste.");
    } else if (!hasSticks(joystick)) {
        Serial.println("Use GAME. Mova o analógico e solte antes de enviar c.");
    } else if (command == 'c') {
        resetSamples();
        // A resting Mini may send no new reports | O Mini em repouso pode ficar em silêncio
        if (sampler.addCenter(joystick.rawAxes())) {
            step = Step::Center;
            Serial.println("Mantenha os analógicos soltos. Envie m antes de mover.");
        } else {
            Serial.println("Sem amostra de repouso. Solte os analógicos e repita c.");
        }
    } else if (command == 'm' && step == Step::Center) {
        step = Step::Range;
        Serial.println("Gire cada analógico até as bordas. Depois envie a.");
    } else if (command == 'a' && step == Step::Range) {
        if (!sampler.finish(settings) || !joystick.setCalibration(settings)) {
            Serial.println("Confira os extremos de cada eixo e repita a, ou reinicie com c.");
            return;
        }
        resetSamples();
        Serial.printf("Centro X/Y=%d/%d | zona morta X/Y=%d/%d\n", settings.x.center,
                      settings.y.center, settings.x.deadZone, settings.y.deadZone);
        Serial.println("Ajuste na RAM. Teste o centro e os extremos antes de salvar com s.");
    } else {
        Serial.println("c repouso | m movimento | a aplicar");
    }
}

void setup() {
    Serial.begin(115200);
    Serial.print("ES32Lab LIB: ");
    Serial.println(ES32LAB_VERSION);
    Serial.println("c repouso | m movimento | a aplicar | t trocar B1/B2 | d padrão RAM | s salvar");
    if (!joystick.begin()) Serial.println("Falha ao iniciar o Bluetooth");
}

void loop() {
    joystick.updateBatch(12, onInput);
    readCommand();

    // Raw byte -> adjusted axis | Byte bruto -> eixo ajustado
    if (joystick.connected() && printTimer.intervalMillis(500)) {
        const auto& raw = joystick.rawAxes();
        Serial.print(joystick.name());
        if (hasSticks(joystick)) {
            const char* stage = step == Step::Center ? "repouso" : step == Step::Range ? "movimento" : "teste";
            Serial.printf(" %s X=%d->%d Y=%d->%d", stage, raw.x, joystick.x(), raw.y, joystick.y());
            if (raw.count == 4) {
                const auto& state = joystick.input();
                Serial.printf(" RX=%d->%d RY=%d->%d", raw.rx, state.rx, raw.ry, state.ry);
            }
        } else {
            const bool tcqi = joystick.model() == ES_Joystick::Model::TCQI;
            Serial.print(tcqi ? " digital" : " use GAME e mova o analógico");
        }
        Serial.println();
    }
    delay(1); // Yield to the system | Cede tempo ao sistema
}
