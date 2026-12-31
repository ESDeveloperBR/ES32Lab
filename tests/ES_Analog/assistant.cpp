// Teste de ponta a ponta do sketch pelo setup() e pelo loop() reais.
// Nenhum dispositivo é aberto. Serial, relógio e conversor são simulados.
#include <Arduino.h>
#include <ES32Lab.h>
#include <driver/adc.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"Falha na linha %d: %s\n",__LINE__,#x); exit(1); } } while (false)

#define P_POT1 P36
#define ES32LAB_VERSION "ES32Lab de teste"

int mode = 1, initCalls = 0, conversionCalls = 0;
static unsigned long clockMs;
static unsigned rawCount, directCount;
static uint16_t values[144];  // nove lotes de dezesseis amostras

static uint16_t getRaw() {
    CHECK(rawCount < 144);
    return values[rawCount++];
}
uint16_t analogRead(uint8_t pin) {
    CHECK(pin == P36);
    return getRaw();
}
int digitalPinToAnalogChannel(uint8_t pin) {
    CHECK(pin == P36);
    return 0;
}
int adc1_get_raw(adc1_channel_t channel) {
    CHECK(channel == ADC1_CHANNEL_0);
    ++directCount;
    return getRaw();
}
void analogSetPinAttenuation(uint8_t pin, adc_attenuation_t atten) {
    CHECK(pin == P36 && atten == ADC_11db);
}
unsigned convert(unsigned raw) {
    ++conversionCalls;
    return mode == 3 ? 65535 : mode == 4 ? raw + 37 : raw;
}
static void signalAt(uint16_t raw) {
    rawCount = 0;
    for (auto &sample : values) sample = raw;
}

struct ES_TimeInterval {
    unsigned long last = 0;
    bool intervalMillis(unsigned long interval) {
        CHECK(interval == 500);
        if (clockMs - last < interval) return false;
        last = clockMs;
        return true;
    }
};

struct FakeSerial {
    const char *next = "";
    int left = 0;
    char output[1024] = {};
    void begin(unsigned long speed) { CHECK(speed == 115200); }
    int available() { return left; }
    int read() {
        CHECK(left > 0);
        --left;
        return *next++;
    }
    void printf(const char *format, ...) {
        va_list args;
        va_start(args, format);
        const size_t offset = strlen(output);
        const int n = vsnprintf(output+offset, sizeof(output)-offset, format, args);
        va_end(args);
        CHECK(n >= 0 && size_t(n) < sizeof(output)-offset);
    }
    void println(const char *line) { printf("%s\n", line); }
} Serial;

// Toda a lógica de leitura, interpretação de comandos, calibração e saída
// vem da cópia intacta do exemplo e do arquivo ES_Analog.cpp da biblioteca.
#include "Analog-CalibrationAssistant.ino"

static void send(const char *text) {
    CHECK(Serial.available() == 0);
    Serial.output[0] = '\0';
    Serial.next = text;
    Serial.left = int(strlen(text));
    loop();
    CHECK(Serial.available() == 0);
}
static bool says(const char *fragment) {
    return strstr(Serial.output, fragment) != nullptr;
}
static bool exactly(const char *expected) {
    return strcmp(Serial.output, expected) == 0;
}
static void checkReset(const char *command) {
    const unsigned before = rawCount;
    send(command);
    CHECK(!hasLowPoint && !sensor.hasCalibration() && rawCount == before);
    CHECK(exactly("Ajuste POT1 perto de 0,4 V. Envie a medida real em mV.\n"));
}
static void badCommand(const char *command) {
    const unsigned before = rawCount;
    const bool pending = hasLowPoint, active = sensor.hasCalibration();
    send(command);
    CHECK(exactly("Use um inteiro de 150 a 2450 mV ou R.\n"));
    CHECK(hasLowPoint == pending && sensor.hasCalibration() == active && rawCount == before);
}

static unsigned testCommands() {
    send("\r\n\n\r");
    CHECK(exactly(""));
    const char *bad[] = {
        "-400\r", "+400\n", "400mV\n", "400 mV\r\n", "400V\n", "0,400\n",
        "0.400\n", "4e2\n", " 400\n", "400 \n", "4 00\n", "400\t\n",
        "R400\n", "400R\n", "Rr\n", "R!\n", "xR\n", "x\n", "04000\n",
        "10000\n", "65535\n", "65536\n", "65936\n", "4294967696\n", "00400\n"
    };
    for (const char *line : bad) badCommand(line);
    static char huge[65540];
    memset(huge, '9', sizeof(huge)-2);
    huge[sizeof(huge)-2] = '\n';
    badCommand(huge);
    send("04");
    CHECK(exactly("") && !hasLowPoint);
    send("00");
    CHECK(exactly("") && !hasLowPoint);
    signalAt(412);
    send("\r");
    CHECK(says("Primeiro par {412, 400}") && rawCount == 144 && hasLowPoint);
    send("\n");
    CHECK(exactly("") && rawCount == 144);
    badCommand("R400\n");
    CHECK(lowPoint.measuredMv == 412 && lowPoint.referenceMv == 400);
    checkReset("r\n");
    for (unsigned i = 0; i <= 9999; ++i) {
        char line[16];
        snprintf(line, sizeof(line), "%u\r\n", i);
        signalAt(415);
        if (i < 150 || i > 2450) {
            badCommand(line);
        } else {
            send(line);
            CHECK(hasLowPoint && !sensor.hasCalibration() && rawCount == 144);
            CHECK(lowPoint.measuredMv == 415 && lowPoint.referenceMv == i);
            CHECK(says("Primeiro par") && !says("Segundo ponto"));
            checkReset("R\r\n");
        }
    }
    return unsigned(sizeof(bad)/sizeof(*bad)) + 1;
}

static void testCaptureErrors() {
    // Uma única amostra recortada invalida o ponto mesmo se o filtro a descartar.
    for (unsigned i = 0; i < 144; ++i) {
        for (int extreme = 0; extreme < 2; ++extreme) {
            signalAt(410);
            values[i] = extreme ? 4095 : 0;
            send("400\r\n");
            CHECK(!hasLowPoint && !sensor.hasCalibration() && says("Captura rejeitada"));
            CHECK(rawCount == (i/16 + 1)*16);
        }
    }
    const uint16_t bad[] = {0, 149, 2451, 3301, 4095, 4096};
    for (uint16_t raw : bad) {
        signalAt(raw);
        send("400\n");
        CHECK(!hasLowPoint && !sensor.hasCalibration() && says("Captura rejeitada"));
    }
    mode = 3;
    signalAt(410);
    send("400\r");
    CHECK(!hasLowPoint && !sensor.hasCalibration() && says("Captura rejeitada"));
    mode = 0;
}

static void testConversation(bool nominal) {
    // Unidades distintas para detectar uso indevido de raw no lugar dos mV.
    mode = 4;
    signalAt(373);
    const uint16_t levels[] = {373, 360, 351, 368, 383, 383, 395, 500, 372};
    for (unsigned i = 0; i < 144; ++i) values[i] = levels[i/16];
    const int before = conversionCalls;
    send("400\r\n");
    CHECK(says("Primeiro par {410, 400}") && says("2,2 V"));
    CHECK(rawCount == 144 && conversionCalls == before + 9);
    CHECK(hasLowPoint && !sensor.hasCalibration());
    // Mesma posição, referência repetida e inversão de uma única coluna.
    const uint16_t second[] = {373, 373, 372, 2188, 2188};
    const char *refs[] = {"400\n", "2200\n", "2200\r\n", "400\r", "399\n"};
    for (unsigned i = 0; i < 5; ++i) {
        signalAt(second[i]);
        send(refs[i]);
        CHECK(says("Segundo ponto inválido") && !sensor.hasCalibration());
        CHECK(hasLowPoint && lowPoint.measuredMv == 410 && lowPoint.referenceMv == 400);
    }
    signalAt(2188);
    values[143] = 4095;
    send("2200\n");
    CHECK(says("Captura rejeitada") && hasLowPoint && !sensor.hasCalibration());
    signalAt(2188);
    send("2200\r\n");
    CHECK(rawCount == 144 && sensor.hasCalibration() && says("Ajuste ativo"));
    CHECK(says("constexpr ES_Analog::Point lowPoint = {410, 400};\n"));
    CHECK(says("applyCalibration = true"));
    CHECK(says("constexpr ES_Analog::Point highPoint = {2225, 2200};\n"));
    signalAt(978);
    send("1000\n");
    CHECK(says("Ajuste já ativo") && rawCount == 0);
    badCommand("RR\r\n");
    clockMs = 499;
    send("");
    CHECK(exactly("") && rawCount == 0);
    clockMs = 500;
    send("");
    CHECK(exactly("Original 1015 mV   Final 1000 mV\n") && rawCount == 16);
    clockMs = 1000;
    signalAt(250);
    send("");
    CHECK(says(nominal ? "Avisos 0x30" : "Avisos 0x10") && !says("Final"));
    clockMs = 1500;
    signalAt(0);
    send("");
    CHECK(says(nominal ? "Avisos 0x2A" : "Avisos 0x0A") && !says("Final"));
    checkReset("R\r\n");
    clockMs = 2000;
    signalAt(978);
    send("");
    CHECK(exactly("") && rawCount == 0);
    // Comandos na mesma fila, incluindo limpeza de erro e reinício em minúscula.
    mode = 0;
    send("x\n400\r\nr\n");
    CHECK(says("Use um inteiro") && says("Primeiro par {978, 400}"));
    CHECK(!hasLowPoint && !sensor.hasCalibration() && rawCount == 144);
}

int main(int argc, char **) {
    const bool nominal = argc == 2;
    setup();
    CHECK(!ready && says("Falha ao iniciar o ADC1") && rawCount == 0);
    mode = nominal ? 2 : 0;
    Serial.output[0] = '\0';
    setup();
    CHECK(ready && !hasLowPoint && !sensor.hasCalibration());
    CHECK(sensor.usesFactoryCalibration() == !nominal && initCalls == 2);
    CHECK(says(ES32LAB_VERSION) && says("0,4 V"));
    const unsigned bad = testCommands();
    testCaptureErrors();
    testConversation(nominal);
    printf("Core %d, %s, Vref %s: OK. 10000 inteiros, %u formatos invalidos, 288 recortes, dialogo e reinicio.\n",
           ESP_ARDUINO_VERSION_MAJOR, directCount ? "adc1_get_raw" : "analogRead",
           nominal ? "nominal" : "eFuse", bad);
}
