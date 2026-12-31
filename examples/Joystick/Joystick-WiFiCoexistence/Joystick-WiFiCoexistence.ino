/**
 * @brief Example - Control Bluetooth discovery while using Wi-Fi
 * | Exemplo - Controle a busca Bluetooth enquanto usa o Wi-Fi
 *
 * Open the Serial Monitor at 115200 baud. With ES_JOY_PLAYERS=2, leave J2 free.
 * Connect J1, send p to pause discovery and press B1. The counter keeps running.
 * Send r to resume. Compare normal (n) and economy (e) modes. Send s for a summary.
 *
 * | Abra o monitor serial a 115200 bit/s. Com ES_JOY_PLAYERS=2, deixe J2 livre.
 * Conecte J1, envie p para pausar a busca e aperte B1. A contagem continua.
 * Envie r para retomar. Compare os modos normal (n) e econômico (e). Envie s para ver o resumo.
 *
 * @warning Fill in the credentials only in a local copy. Never publish them.
 * | Preencha as credenciais apenas em uma cópia local. Nunca as publique.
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
#include <WiFi.h>        // ESP32 Wi-Fi | Wi-Fi do ESP32

// An empty SSID leaves Wi-Fi off | Um SSID vazio mantém o Wi-Fi desligado
const char WIFI_SSID[] = "";
const char WIFI_PASSWORD[] = "";

ES_Joystick players[ES_JOY_PLAYERS];
unsigned totals[ES_JOY_PLAYERS] = {};
ES_TimeInterval summaryTimer;

void showStatus() {
    // Only report connectivity | Mostra apenas o estado da conexão
    const char* wifi = "desligado";
    if (WIFI_SSID[0]) wifi = WiFi.status() == WL_CONNECTED ? "conectado" : "sem conexao";
    const bool economy = ES_Joystick::discoveryMode() == ES_Joystick::DiscoveryMode::ECONOMY;
    Serial.printf("Wi-Fi=%s modo=%s busca pausada=%s ativa=%s\n", wifi,
                  economy ? "economico" : "normal", ES_Joystick::discoveryPaused() ? "sim" : "nao",
                  ES_Joystick::discoveryActive() ? "sim" : "nao");

    for (unsigned i = 0; i < ES_JOY_PLAYERS; ++i) {
        const auto& pad = players[i];
        const bool freeSlot = pad.phase() == ES_Joystick::Phase::SEARCHING;
        Serial.printf("J%u %s B1=%u descartes=%lu\n", i + 1, freeSlot ? "livre" : pad.status(),
                      totals[i], (unsigned long)pad.dropped());
    }
}

// Discovery is shared by all players | Todos os jogadores compartilham a busca
void readCommand() {
    if (!Serial.available()) return;
    switch (Serial.read()) {
        case 'p': ES_Joystick::pauseDiscovery(); break;
        case 'r': ES_Joystick::resumeDiscovery(); break;
        case 'n': ES_Joystick::setDiscoveryMode(ES_Joystick::DiscoveryMode::NORMAL); break;
        case 'e': ES_Joystick::setDiscoveryMode(ES_Joystick::DiscoveryMode::ECONOMY); break;
        case 's': break;
        default: return; // Ignore line endings | Ignora as quebras de linha
    }
    showStatus();
}

void setup() {
    Serial.begin(115200);
    Serial.print("ES32Lab LIB: ");
    Serial.println(ES32LAB_VERSION);
    Serial.println("p pausa | r retoma | n normal | e econômico | s status");

    for (unsigned i = 0; i < ES_JOY_PLAYERS; ++i) {
        if (!players[i].begin()) Serial.printf("Falha ao iniciar J%u\n", i + 1);
    }

    // Start Wi-Fi without waiting for a connection | Inicia o Wi-Fi sem aguardar a conexão
    if (WIFI_SSID[0]) {
        WiFi.persistent(false);
        WiFi.mode(WIFI_STA);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
    showStatus();
}

void loop() {
    // Keep polling even when discovery is paused | Atualiza os controles mesmo com a busca pausada
    for (unsigned i = 0; i < ES_JOY_PLAYERS; ++i) {
        players[i].update();
        if (players[i].justPressed(ES_Joystick::BUTTON1)) ++totals[i];
    }
    readCommand();
    if (summaryTimer.intervalMillis(2000)) showStatus();
    delay(1); // Yield to the system | Cede tempo ao sistema
}
