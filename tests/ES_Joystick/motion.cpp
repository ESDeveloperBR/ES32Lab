#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include "controllers/PS4/Motion.h"

static void checkEmpty(const esjoy::Motion& m) {
    assert(!m.available() && m.samples() == 0);
    for (unsigned i = 0; i < 3; ++i)
        assert(m.accel[i] == 0 && m.gyro[i] == 0);
}

int main() {
    esjoy::Motion m;
    checkEmpty(m);
    uint8_t data[80] = {0x11, 0x80};
    // A constant or empty motion payload cannot prove that the sensors work.
    assert(m.decode(data, 78) && m.available() && m.samples() == 1);
    assert(m.decode(data, 78) && m.samples() == 2);
    data[14] = 0xA1;
    data[27] = 0x4C;
    for (int i = -32768; i <= 32767; ++i) {
        int values[6];
        for (unsigned k = 0; k < 6; ++k) {
            values[k] = int((i + 32768 + k * 7001) % 65536) - 32768;
            const uint16_t u = uint16_t(values[k]);
            data[15 + 2 * k] = uint8_t(u);
            data[16 + 2 * k] = uint8_t(u >> 8);
        }
        assert(m.decode(data, 78) && m.available() && m.samples() == unsigned(i + 32771));
        for (unsigned k = 0; k < 3; ++k) {
            assert(m.gyro[k] == values[k]);
            assert(m.accel[k] == values[k + 3]);
        }
    }
    const auto before = m;
    assert(!m.decode(nullptr, 78));
    for (unsigned len = 0; len <= sizeof(data); ++len)
        if (len != 78) assert(!m.decode(data, len));
    for (unsigned id = 0; id < 256; ++id) {
        data[0] = uint8_t(id);
        if (id != 0x11) assert(!m.decode(data, 78));
    }
    data[0] = 0x11;
    for (unsigned flags = 0; flags < 128; ++flags) {
        data[1] = uint8_t(flags);
        assert(!m.decode(data, 78));
    }
    assert(m.available() && m.samples() == before.samples());
    for (unsigned i = 0; i < 3; ++i)
        assert(m.accel[i] == before.accel[i] && m.gyro[i] == before.gyro[i]);
    for (unsigned flags = 128; flags < 256; ++flags) {
        data[1] = uint8_t(flags);
        assert(m.decode(data, 78));
    }
    const uint8_t simple[10] = {0x01};
    assert(!m.decode(simple, 10));
    checkEmpty(m);
    assert(m.decode(data, 78) && m.samples() == 1);
    m.reset();
    checkEmpty(m);
    puts("Motion: all signed 16-bit vectors on six axes, report validation and reset total=65536");
    return 0;
}
