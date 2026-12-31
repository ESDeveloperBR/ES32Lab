/**
 * @brief Example - Manage Bluetooth controllers in the Serial Monitor
 * | Exemplo - Gerencie os controles Bluetooth pelo monitor serial
 *
 * Open the Serial Monitor at 115200 baud. Send one command at a time.
 * Connect a controller, press B1 and send L to find its ID. Send B to block it.
 * To allow it again, send its ID (for example #02), then send U.
 * Send A to work with the active controller again.
 *
 * | Abra o monitor serial a 115200 bit/s. Envie um comando de cada vez.
 * Conecte um controle, pressione B1 e envie L para descobrir o ID. Envie B para bloqueá-lo.
 * Para liberá-lo, envie o ID (por exemplo #02) e depois envie U.
 * Envie A para voltar a usar o controle conectado.
 *
 * @warning F forgets one controller and T forgets all registered controllers.
 * Check the selection before sending ! separately. You may need to pair again.
 * | F esquece um controle e T esquece todos os controles cadastrados.
 * Confira a seleção antes de enviar ! separadamente. Pode ser necessário parear novamente.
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
#include <ES32Lab.h>     // Timers | Temporizadores
#include "PairingPanel.h"

ES_Joystick joystick;
PairingPanel panel;
char operation = 0;
uint8_t operationId = 0;
ES_TimeInterval confirmationTimer, serialTimer;
uint8_t selectedId = 0; // Zero follows the active controller | Zero acompanha o controle atual
uint8_t pendingId = 0;
char pending = 0;
bool processing = false;

void showHelp() {
    Serial.println("L lista | A seleciona o atual | #02 seleciona o ID 02 | ? ajuda");
    Serial.println("D desconecta o atual | B bloqueia | U desbloqueia o ID selecionado");
    Serial.println("F esquece o selecionado | T esquece todos os cadastrados");
    Serial.println("Envie um comando por vez. Para confirmar F ou T, aguarde o aviso.");
}

// The ID identifies a controller. J1 is its slot on the board.
// | O ID identifica o controle. J1 indica a posição que ele ocupa na placa.
void showController(const ES_Joystick::Pairing& item) {
    const char* model = item.model == ES_Joystick::Model::PS4 ? "PS4" :
                        item.model == ES_Joystick::Model::MINI ? "MOCUTE-032" : "TCQI";
    Serial.printf("#%02u %s | %s | %s", item.id, model,
                  item.registered ? "cadastrado" : "sem cadastro",
                  item.blocked ? "bloqueado" : "liberado");
    if (item.player) Serial.printf(" | J%u", item.player);
    Serial.println();
}

void listControllers() {
    ES_Joystick::Pairing item;
    unsigned count = 0;
    for (uint8_t id = 1; id <= ES_Joystick::pairingCapacity(); ++id) {
        if (!ES_Joystick::pairing(id, item)) continue;
        showController(item);
        ++count;
    }
    if (!count) Serial.println("Lista vazia.");
    if (selectedId) Serial.printf("Seleção fixa #%02u\n", selectedId);
    else Serial.println("Seleção automática do controle atual.");
}

void cancelConfirmation() {
    if (pending) panel.message("Pedido cancelado");
    if (pending) Serial.println("Confirmação cancelada.");
    pending = 0;
}

// A request can finish on a later update. | A operação pode terminar em outra leitura.
void requestStarted(bool accepted, char action, uint8_t id) {
    operation = action;
    operationId = id;
    panel.message(accepted ? "Aguarde..." : "Pedido recusado", id, !accepted);
    processing = accepted;
    Serial.println(accepted ? "Pedido aceito. Aguarde." : "Pedido recusado. Confira com L.");
}

void checkResult() {
    if (!processing) return;
    const auto status = ES_Joystick::pairingStatus();
    if (status == ES_Joystick::PairingStatus::BUSY) return;
    processing = false;
    panel.result(operation, operationId, status == ES_Joystick::PairingStatus::DONE);
    if (status == ES_Joystick::PairingStatus::DONE) Serial.println("Operação concluída.");
    else Serial.println("Falha na operação. Confira a lista.");
    ES_Joystick::Pairing item;
    if (selectedId && !ES_Joystick::pairing(selectedId, item)) selectedId = 0;
    listControllers();
}

// Confirm the original ID only. | Confirma apenas o ID indicado no aviso.
void confirmForget() {
    const char action = pending;
    pending = 0;
    if (action == 'T') requestStarted(ES_Joystick::forgetAll(), action, 0);
    else if (action == 'F') requestStarted(ES_Joystick::forget(pendingId), action, pendingId);
    else Serial.println("Nenhuma confirmação pendente.");
}

void runCommand(char key, uint8_t id) {
    if (key == '!') return confirmForget();
    cancelConfirmation();
    if (key == '?') return showHelp();
    if (key == 'L') return listControllers();
    if (processing) {
        Serial.println("Aguarde o fim da operação.");
        return;
    }
    if (key == 'A') {
        selectedId = 0;
        panel.message("Selecao automatica");
        Serial.println("Seleção automática do controle atual.");
        return;
    }
    ES_Joystick::Pairing item;
    if (key == '#') {
        if (!id || !ES_Joystick::pairing(id, item)) {
            panel.message("ID inexistente", 0, true);
            Serial.println("ID inexistente. Seleção mantida. Confira com L.");
            return;
        }
        selectedId = id;
        panel.message("Selecionado", id);
        Serial.println("Selecionado");
        return showController(item);
    }
    if (key == 'T') {
        panel.message("Esquecer TODOS?  ! ou ?", 0, true);
        listControllers();
        Serial.println("Esquecer TODOS os controles cadastrados?");
    } else {
        const uint8_t target = selectedId ? selectedId : joystick.pairingId();
        if (!target || !ES_Joystick::pairing(target, item)) {
            panel.message("Selecione um controle", 0, true);
            Serial.println("Conecte um controle ou selecione um ID da lista com # e dois dígitos.");
            return;
        }
        if (key == 'D') {
            if (target != joystick.pairingId()) Serial.println("Este controle está desconectado.");
            else {
                joystick.disconnect();
                panel.message("Desconectando", target);
                Serial.println("Desconexão solicitada. O pareamento foi mantido.");
            }
            return;
        }
        if (key == 'B')
            return requestStarted(selectedId ? ES_Joystick::block(target) : joystick.block(), key, target);
        if (key == 'U') return requestStarted(ES_Joystick::unblock(target), key, target);
        if (key != 'F') return showHelp();
        if (!item.registered) {
            Serial.println("Sem cadastro para esquecer. Use U para retirar o bloqueio.");
            return;
        }
        pendingId = target;
        panel.message("Esquecer?  ! ou ?", target, true);
        showController(item);
        Serial.printf("Esquecer somente #%02u?\n", pendingId);
    }
    pending = key;
    confirmationTimer.resetMillis();
    Serial.println("Envie ! em até 15 segundos para confirmar ou ? para cancelar.");
}

// Accept one message with or without a line ending. Keep polling while it arrives.
// | Aceita uma mensagem com ou sem fim de linha. A leitura do controle continua.
void readCommand() {
    static uint8_t message[4];
    static unsigned length = 0;
    while (Serial.available()) {
        const int c = Serial.read();
        if (c == '\r' || c == '\n') continue;
        if (length < sizeof(message)) message[length++] = uint8_t(c);
        serialTimer.resetMillis();
    }
    if (!length || !serialTimer.intervalMillis(100)) return;
    if (length == 1 && message[0] != '#') {
        runCommand(toupper(message[0]), 0);
    } else if (length == 3 && message[0] == '#' && isDigit(message[1]) && isDigit(message[2])) {
        runCommand('#', 10 * (message[1] - '0') + message[2] - '0');
    } else {
        cancelConfirmation();
        Serial.println("Envie um comando por vez, como L ou #02.");
    }
    length = 0;
}

void onInput(const ES_Joystick& pad, ES_Joystick::BatchEvent event) {
    if (event == ES_Joystick::BatchEvent::SESSION) {
        // Never pass a confirmation to the next controller.
        // | O próximo controle nunca herda uma confirmação.
        cancelConfirmation();
        Serial.println(pad.status());
    } else if (pad.justPressed(ES_Joystick::BUTTON1)) {
        panel.countPress();
        Serial.printf("B1 %s #%02u\n", pad.name(), pad.pairingId());
    }
}

void setup() {
    Serial.begin(115200);
    panel.begin();
    Serial.print("ES32Lab LIB: ");
    Serial.println(ES32LAB_VERSION);
    if (!joystick.begin()) {
        panel.message("Falha no Bluetooth", 0, true);
        Serial.println("Falha ao iniciar o Bluetooth.");
        return;
    }
    showHelp();
    Serial.println(joystick.status());
}

void loop() {
    static uint8_t previousId = 0;
    joystick.updateBatch(12, onInput);
    const uint8_t activeId = joystick.pairingId();
    if (activeId != previousId) {
        cancelConfirmation();
        previousId = activeId;
        if (activeId) Serial.printf("Ativo #%02u %s\n", activeId, joystick.name());
    }
    checkResult();
    if (pending && confirmationTimer.intervalMillis(15000)) cancelConfirmation();
    readCommand();
    panel.update(joystick, selectedId);
}
