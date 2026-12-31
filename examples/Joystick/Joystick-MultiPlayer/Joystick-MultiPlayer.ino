/**
 * @brief Example - Read up to four players independently
 * | Exemplo - Leia até quatro jogadores de forma independente
 *
 * For four players, connect a MOCUTE-032 and up to three PS4 controllers.
 * Each player has a separate object and a separate B1 counter.
 *     players[i].update();
 * Press X on two controllers at once. Release one and check which player is still holding X.
 *
 * | Para quatro jogadores, conecte um MOCUTE-032 e até três controles de PS4.
 * Cada jogador tem um objeto e um contador de B1 próprios.
 *     players[i].update();
 * Pressione X em dois controles juntos. Solte um deles e confira qual jogador ainda segura X.
 *
 * @warning For four Classic Bluetooth players, set ES_JOY_PLAYERS to 4 and ES_JOY_TCQI to 0 in src/ES_Joystick/core/Config.h.
 * | Para quatro jogadores por Bluetooth clássico, ajuste ES_JOY_PLAYERS para 4 e ES_JOY_TCQI para 0 em src/ES_Joystick/core/Config.h.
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
#include <ES32Lab.h>     // ES32Lab library | Biblioteca ES32Lab

ES_Joystick players[ES_JOY_PLAYERS]; // One object per slot | Um objeto por vaga
unsigned totals[ES_JOY_PLAYERS] = {}; // All start at zero | Todos começam em zero

void setup() {
    // --- Serial monitor | Monitor serial ---
    Serial.begin(115200);
    Serial.print("ES32Lab LIB: ");
    Serial.println(ES32LAB_VERSION);

    // --- Reserve slots in order | Reserva as vagas em ordem ---
    for (unsigned i = 0; i < ES_JOY_PLAYERS; ++i) {
        if (!players[i].begin()) {
            Serial.printf("Falha ao iniciar J%u\n", i + 1);
            return;
        }
        Serial.printf("J%u %s\n", i + 1, players[i].status());
    }
}

void loop() {
    // --- Poll every slot, including empty ones | Atualiza todas as vagas, inclusive as vazias ---
    for (unsigned i = 0; i < ES_JOY_PLAYERS; ++i) {
        const auto previousPhase = players[i].phase();
        players[i].update();
        if (players[i].phase() != previousPhase) {
            Serial.printf("J%u %s\n", i + 1, players[i].status());
            if (players[i].connected()) Serial.printf("J%u %s\n", i + 1, players[i].name());
        }
        if (!players[i].connected()) continue; // Check the next slot | Passa à próxima vaga

        // --- Only this player scores | Soma apenas para este jogador ---
        if (players[i].justPressed(ES_Joystick::BUTTON1)) {
            ++totals[i];
            Serial.printf("J%u B1 x %u\n", i + 1, totals[i]);
        }
        if (players[i].justReleased(ES_Joystick::BUTTON1)) {
            Serial.printf("J%u B1 solto\n", i + 1);
        }
    }
}
