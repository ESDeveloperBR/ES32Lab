#define TEST_PS4_OUTPUTS 1
#include "SimulatedTransport.h"

int main() {
    using namespace bench;
    auto& j = pads[0];
    miniIndex = N;
    addresses[0][5] = 1;
    unsigned total = 0;
#define CHECK(expr) do { if (!(expr)) { printf("Pulse failed at line %d\n", __LINE__); return 1; } ++total; } while (0)
    CHECK(j.begin());
    j.update();
    CHECK(openChannel(0, false) && openChannel(0, true));
    j.update();
    sendButton(0, false);
    j.update();
    CHECK(j.connected() && timerCount == 0);

    // A color sent before disabling autoRGB must not leak from the callback.
    deferCallbacks = true;
    nowMs += 150;
    j.update();
    CHECK(pendingCount == 1);
    j.autoRGB(false);
    flushCallbacks();
    CHECK(tx[0] == 0);
    failTimerCreate = true;
    CHECK(!j.vibrate(42, 19) && !j.leftMotor() && !j.rightMotor());
    failTimerCreate = false;
    CHECK(j.vibrate(42, 19, 100));
    j.update();
    auto& report = lastReport[0];
    CHECK(timerCount == 1 && timers[0].timeout == 101000);
    CHECK(report[4] == 1 && report[7] == 19 && report[8] == 42);
    CHECK(j.leftMotor() == 42 && j.rightMotor() == 19);
    const auto fire = [] { timers[0].args.callback(timers[0].args.arg); };

    // A stale timer wakeup must not cancel a replacement pulse.
    nowMs += 80;
    CHECK(j.vibrate(90, 100, 500));
    j.update();
    nowMs += 21;
    fire();
    CHECK(j.leftMotor() == 90 && report[7] == 100 && report[8] == 90);
    nowMs += 480;
    fire(); // No polling during a stalled game frame.
    CHECK(!j.leftMotor() && !j.rightMotor() && !report[7] && !report[8]);

    // Explicit stops and failed timer arms must also stop without another poll.
    CHECK(j.vibrate(102, 56));
    j.update();
    CHECK(j.stopVibration() && !report[7] && !report[8]);
    CHECK(j.vibrate(70, 30));
    j.update();
    failTimerStart = true;
    CHECK(!j.vibrate(10, 45));
    CHECK(!report[7] && !report[8] && !j.leftMotor());
    failTimerStart = false;
    CHECK(timerCount == 1);

    // If the stack was busy until after the deadline, do not start a late pulse.
    deferCallbacks = true;
    CHECK(j.vibrate(100, 50, 10));
    j.update();
    nowMs += 20;
    flushCallbacks();
    CHECK(!report[7] && !report[8]);
    j.autoRGB(true);
    nowMs += 150;
    j.update();
    CHECK(report[4] == 3);
    j.autoRGB(false);
    CHECK(j.vibrate(0, 55, 500));
    j.update();
    CHECK(report[4] == 1 && report[7] == 55 && !report[9]);
    CHECK(j.setRGB(4, 8, 16));
    j.update();
    CHECK(report[4] == 3 && report[9] == 4 && report[7] == 55);
    j.disconnect();
    CHECK(!report[7] && !report[8] && !j.rightMotor());
    j.update();
    CHECK(!j.connected());
    const unsigned before = tx[0];
    nowMs += 500;
    fire();
    CHECK(tx[0] == before);
    printf("Pulse deadline and output cancellation total=%u\n", total);
}
