/**
 * @brief Example - Test one controller at a time on the ES32Lab
 * | Exemplo - Teste um controle por vez na ES32Lab
 *
 * Press OPTIONS (PS4) or START (MOCUTE) to change pages. The Serial Monitor
 * at 115200 baud also accepts 1..7 and ? for a report. Check both touch slots.
 * | Troque de tela com OPTIONS (PS4) ou START (MOCUTE). No monitor serial
 * a 115200 bit/s, envie 1 a 7 ou ? para o relatório. Observe os dois toques.
 *
 * Check the PS4 battery estimate at the top of every page. Send ? for details.
 * | Confira a carga estimada do PS4 no topo de cada tela. Envie ? para ver os detalhes.
 *
 * On page 4 only, test X (RGB), L1/R1 (motors) and Triangle (short beep).
 * Confirm each result with Up or Down. Circle stops the test. Remove headphones first.
 * | Só na tela 4, teste X (cor), L1/R1 (motores) e triângulo (bipe curto).
 * Confirme cada resultado com cima ou baixo. Círculo interrompe. Retire o fone antes.
 *
 * PS4 page 6: tilt, then rotate the controller. X clears the observed ranges.
 * Page 7: plug a headset into the pad. Press X for 15 s of metering without recording.
 * Speak, then pause. Up/Down confirms the response. Circle cancels the test.
 * | PS4, tela 6. Incline e depois gire o controle. X zera as faixas observadas.
 * Tela 7. Conecte um fone com microfone ao controle. X mede o nível por 15 s
 * sem gravar voz. Fale e faça pausas. Cima/baixo confirma a resposta. Círculo cancela.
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
#include <ES32Lab.h>
#include "DiagnosticState.h"
#ifndef ES_JOY_DIAGNOSTICS_HEADLESS
#include "DiagnosticPanel.h"
DiagnosticPanel panel;
#endif

ES_Joystick joystick;
DiagnosticState test;
ES_TimeInterval screenTimer, traceTimer;
const char* const outputNames[] = {"RGB", "L1", "R1", "BEEP"};

void printTouch() {
    const auto& touch = joystick.touch();
    Serial.printf("TOUCH mask=%u click=%u", test.contacts, joystick.pressed(ES_Joystick::TOUCHPAD));
    for (unsigned slot = 0; slot < 2; ++slot) {
        const auto& p = touch.point(slot);
        if (p.active) Serial.printf(" P%u=%u,%u id=%u", slot + 1, p.x, p.y, p.id);
    }
    Serial.println();
}

void printReport() {
    Serial.printf("REPORT %s %s page=%u packets=%lu peak=%u drops=%lu\n",
                  joystick.status(), joystick.name(), test.page, (unsigned long)joystick.packets(),
                  (unsigned)joystick.queuePeak(), (unsigned long)joystick.dropped());
    if (!joystick.connected()) return;
    Serial.printf("D-pad U/D/L/R=%lu/%lu/%lu/%lu buttons=0x%04X presses=",
                  (unsigned long)test.arrows[0], (unsigned long)test.arrows[1],
                  (unsigned long)test.arrows[2], (unsigned long)test.arrows[3], test.seen);
    for (unsigned i = 0; i < 14; ++i) Serial.printf(" %lu", (unsigned long)test.presses[i]);
    Serial.println();
    const char* const names[] = {"X", "Y", "RX", "RY"};
    for (unsigned i = 0; i < test.axes; ++i)
        Serial.printf("%s=[%d,%d] ", names[i], test.minimum[i], test.maximum[i]);
    if (test.axes) Serial.println();
    if (joystick.model() != ES_Joystick::Model::PS4) return;
#if ES_JOY_PS4 && ES_JOY_BATTERY
    // A cable alone does not confirm charging. | O cabo sozinho não confirma a recarga.
    const auto b = joystick.battery();
    if (b.available()) Serial.printf("BATTERY %d%%", int(b.percent));
    else Serial.print("BATTERY --");
    Serial.printf(" cabo=%u carregando=%u completa=%u\n", unsigned(b.cableConnected),
                  unsigned(b.charging), unsigned(b.full));
#endif
    const auto& t = joystick.touch();
    const auto confirmed = ES_Joystick::Capability::CONFIRMED;
    Serial.printf("L2/R2 peak=%u/%u analog=%s/%s\n", test.peaks[0], test.peaks[1],
                  joystick.capability(ES_Joystick::Feature::ANALOG_L2) == confirmed ? "OK" : "?",
                  joystick.capability(ES_Joystick::Feature::ANALOG_R2) == confirmed ? "OK" : "?");
    printTouch();
    Serial.printf("TOUCH max=%u samples=%lu invalid=%lu clamped=%lu\n", test.maxTouches,
                  (unsigned long)t.samples(), (unsigned long)t.invalid(), (unsigned long)t.clamped());
    for (unsigned i = 0; i < 4; ++i)
        Serial.printf("%s=%s ", outputNames[i], test.outputs[i] == 0 ? "?" :
                      test.outputs[i] > 0 ? "OK" : "FALHA");
    Serial.println();
    Serial.printf("MOTION samples=%lu", (unsigned long)joystick.motion().samples());
    if (test.haveMotion)
        for (unsigned i = 0; i < 6; ++i)
            Serial.printf(" %c%c=[%d,%d]", i < 3 ? 'A' : 'G', "XYZ"[i % 3], test.low[i], test.high[i]);
    Serial.println();
    const auto mic = joystick.microphone();
    Serial.printf("MIC fone=%u plug=%u ativo=%u quadros=%lu invalidos=%lu pico=%u resposta=%s\n",
                  mic.headphones, mic.plugged, mic.active, (unsigned long)mic.frames,
                  (unsigned long)mic.invalid, mic.peak, test.micAnswer > 0 ? "SIM" :
                  test.micAnswer < 0 ? "NAO" : test.micCancelled ? "CANCELADO" : "?");
}

void stopTest() {
    joystick.noTone();
    joystick.stopVibration();
    joystick.autoRGB(true);
    test.color = 0;
    test.pending = -1;
}

void cancelMic() {
    if (!test.micRunning) return;
    joystick.stopMicrophoneTest();
    test.micRunning = false;
    test.micCancelled = true;
    Serial.println("MIC cancelado");
}

void selectPage(uint8_t page) {
    if (test.page == 4 && page != 4 && joystick.model() == ES_Joystick::Model::PS4) stopTest();
    if (test.page == 7 && page != 7) cancelMic();
    test.page = page;
    Serial.printf("PAGE %u\n", page);
    if (page == 5) printReport();
}

// Start only on X. Plugging in a headset alone never enables its microphone.
// | Só X inicia o teste. Conectar o fone sozinho não liga o microfone.
void testMicrophone(uint16_t buttons, uint8_t arrows) {
    using J = ES_Joystick;
    if (buttons & J::BUTTON2) {
        cancelMic();
    } else if (buttons & J::BUTTON1) {
        if (!joystick.startMicrophoneTest()) {
            Serial.println("MIC confira o fone com microfone e aguarde o fim do teste anterior");
            return;
        }
        test.micRunning = test.micTried = true;
        test.micCancelled = false;
        test.micAnswer = 0;
        test.quiet = 100;
        test.seconds = 15;
        test.micTime.resetMillis();
        Serial.println("MIC 15 s | silêncio, fale, silêncio");
    } else if (test.micTried && !test.micRunning && !test.micCancelled &&
               (arrows == J::UP || arrows == J::DOWN)) {
        test.micAnswer = arrows == J::UP ? 1 : -1;
        printReport();
    }
}

void serviceDiagnostics() {
    if (!joystick.connected() || joystick.model() != ES_Joystick::Model::PS4) return;
    // A basic PS4 report has buttons, but no touch or motion.
    // | Alguns controles enviam só botões até a consulta do relatório completo.
    if (!test.requested && !joystick.motion().available() && test.sessionTime.intervalMillis(1000)) {
        test.requested = joystick.requestExtendedReport();
        Serial.println("PS4 consulta de relatório completo");
    }
    if (!test.micRunning) return;
    const auto mic = joystick.microphone();
    if (!mic.active) {
        test.micRunning = false;
        test.micCancelled = !mic.headphones || !mic.plugged;
        printReport();
        return;
    }
    const unsigned elapsed = test.micTime.stopwatchStopMillis();
    test.seconds = elapsed < 15000 ? 15 - elapsed / 1000 : 0;
    if (mic.frames && elapsed >= 200 && mic.level < test.quiet) test.quiet = mic.level;
}

// Only a person can confirm the physical result. Keep left and right separate.
// | Só quem usa o controle pode confirmar o resultado físico. Avalie cada motor.
void confirmOutput(bool yes) {
    if (test.pending < 0) return;
    const int i = test.pending;
    test.pending = -1;
    test.outputs[i] = yes ? 1 : -1;
    using Feature = ES_Joystick::Feature;
    using Capability = ES_Joystick::Capability;
    const auto result = yes ? Capability::CONFIRMED : Capability::UNAVAILABLE;
    if (i == 0) joystick.setCapability(Feature::RGB, result);
    else if (i == 3) joystick.setCapability(Feature::SPEAKER, result);
    else joystick.setCapability(Feature::VIBRATION, test.outputs[1] == test.outputs[2]
                                                     ? result : Capability::UNKNOWN);
    Serial.printf("OUTPUT %s=%s\n", outputNames[i], yes ? "OK" : "FALHA");
}

void testOutput(uint16_t buttons, uint8_t arrows) {
    using J = ES_Joystick;
    if (buttons & J::BUTTON2) {
        stopTest();
        Serial.println("OUTPUT cancelado");
        return;
    }
    int i = -1;
    bool accepted = false;
    if (buttons & J::BUTTON1) {
        i = 0;
        test.color = test.color % 3 + 1;
        accepted = joystick.setRGB(test.color == 1 ? 255 : 0, test.color == 2 ? 255 : 0,
                                   test.color == 3 ? 255 : 0);
    } else if (buttons & J::L1) {
        i = 1;
        accepted = joystick.vibrate(150, 0, 360);
    } else if (buttons & J::R1) {
        i = 2;
        accepted = joystick.vibrate(0, 180, 360);
    } else if (buttons & J::BUTTON4) {
        i = 3;
        accepted = joystick.tone(1000, 200);
    } else {
        if (arrows == J::UP || arrows == J::DOWN) confirmOutput(arrows == J::UP);
        return;
    }
    // A cancelled retry preserves the last answer. | Cancelar mantém a resposta anterior.
    test.pending = accepted ? i : -1;
    Serial.printf("OUTPUT %s %s\n", outputNames[i], accepted ? "cima=y baixo=n" : "recusado");
}

// Record every input report, including pulses shorter than a display frame.
// | Registre cada relatório, mesmo que o pulso dure menos que um quadro da tela.
void onInput(const ES_Joystick& pad, ES_Joystick::BatchEvent event) {
    if (event == ES_Joystick::BatchEvent::SESSION) {
        test = DiagnosticState{};
        test.sessionTime.resetMillis();
        return;
    }
    const uint16_t previous = test.buttons;
    const uint8_t arrows = test.directions, contacts = test.contacts;
    const auto mode = test.mode;
    test.record(pad);
    const uint16_t down = test.buttons & ~previous;
    const uint8_t direction = test.directions & ~arrows;
    if (down || direction || mode != test.mode)
        Serial.printf("INPUT %s mode=%u dir=%X buttons=%04X B1=%lu\n", pad.name(), unsigned(test.mode),
                      test.directions, test.buttons, (unsigned long)test.presses[0]);
    if (contacts != test.contacts || ((previous ^ test.buttons) & ES_Joystick::TOUCHPAD))
        printTouch();
    const bool ps4 = pad.model() == ES_Joystick::Model::PS4;
    if (down & ES_Joystick::START) {
        if (ps4) selectPage(test.page % 7 + 1);
        else selectPage(test.page == 1 ? 2 : test.page == 2 ? 5 : 1);
    } else if (ps4 && test.page == 4) testOutput(down, direction);
    else if (ps4 && test.page == 6 && (down & ES_Joystick::BUTTON1)) test.resetMotion();
    else if (ps4 && test.page == 7) testMicrophone(down, direction);
}

void setup() {
    Serial.begin(115200);
    Serial.print("ES32Lab LIB: ");
    Serial.println(ES32LAB_VERSION);
    Serial.println("1 botões | 2 eixos | 3 touch | 4 saídas | 5 resumo | 6 movimento | 7 mic | ? relatório");
    if (!joystick.begin(&Serial)) Serial.println("Falha ao iniciar o Bluetooth");
#ifndef ES_JOY_DIAGNOSTICS_HEADLESS
    panel.begin();
#endif
}

void loop() {
    joystick.updateBatch(12, onInput);
    serviceDiagnostics();
    if (Serial.available()) {
        const int key = Serial.read();
        if (key == '?') printReport();
        else if (joystick.connected()) {
            if (key >= '1' && key <= '7') selectPage(key - '0');
            if (key == 'y' || key == 'n') {
                if (test.page == 7) testMicrophone(0, key == 'y' ? ES_Joystick::UP : ES_Joystick::DOWN);
                else confirmOutput(key == 'y');
            }
        }
    }
    if (joystick.connected() && traceTimer.intervalMillis(180)) {
        if (test.page == 6 && joystick.motion().available()) {
            const auto& m = joystick.motion();
            Serial.printf("ACC %d %d %d GYRO %d %d %d\n", m.accel[0], m.accel[1], m.accel[2],
                          m.gyro[0], m.gyro[1], m.gyro[2]);
        }
        if (test.page == 7 && test.micRunning) {
            const auto mic = joystick.microphone();
            Serial.printf("MIC %u s nivel=%u pico=%u quadros=%lu\n", test.seconds, mic.level,
                          mic.peak, (unsigned long)mic.frames);
        }
        if (test.page == 3 && test.contacts) printTouch();
        if (test.page == 2 && joystick.rawAxes().count) {
            const auto& s = joystick.input();
            Serial.printf("AXES X=%d Y=%d RX=%d RY=%d L2=%u R2=%u\n",
                          s.x, s.y, s.rx, s.ry, s.l2, s.r2);
        }
    }
#ifndef ES_JOY_DIAGNOSTICS_HEADLESS
    if (screenTimer.intervalMillis(40)) panel.draw(joystick, test);
#endif
    delay(1); // Let the radio run | Cede tempo ao rádio
}
