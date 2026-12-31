// Exercise the IDF 5.x BTU queue through production entry points. Each case
// starts with a fresh radio, including failures before Classic registration.
#define TEST_PS4_OUTPUTS 1
#define TEST_PS4_TONE 1
#define TEST_PS4_SENSORS 1
#include "SimulatedTransport.h"
#include "controllers/PS4/Tone.cpp"

namespace {
using namespace bench;
using namespace esjoy::detail;
unsigned total;
#define CHECK(expr) do { if (!(expr)) return __LINE__; ++total; } while (0)

int failedRegistration(bool missing) {
    auto& j = pads[0];
    missingThread = missing;
    rejectPosts = !missing;
    deferCallbacks = true;
    CHECK(!j.begin() && j.phase() == Phase::ERROR && !j.player());
    CHECK(postAttempts == (missing ? 0u : 1u) && !pendingCount && !cb);
    CHECK(radio == Radio::ERROR && slots[0].status == Phase::STOPPED);
    CHECK(!slots[0].queue && !slots[0].player && !freeSlot());
    // The first queue belongs to the player. Any BLE queues belong to the
    // radio and may still be in use by registered callbacks.
    const unsigned allocated = queuesCreated;
    CHECK(allocated && queuesDeleted && !queues[0].capacity);
    CHECK(!j.begin() && !j.update() && queuesCreated == allocated);
    return 0;
}

#if ES_JOY_TCQI
int failedBleQueue(unsigned index) {
    failQueueAt = index;
    CHECK(!pads[0].begin() && radio == Radio::ERROR);
    CHECK(!gapBLE && !hostBLE.callback && !postAttempts);
    CHECK(queuesCreated == 2 && queuesDeleted == 2);
    CHECK(!slots[0].queue && !pads[0].player());
    return 0;
}
#endif

int retrySession() {
    auto& j = pads[0];
    auto& slot = slots[0];
    miniIndex = N;
    addresses[0][5] = 1;
    CHECK(j.begin());
    j.pauseDiscovery();
    j.autoRGB(false);
    CHECK(openChannel(0, false) && j.update() && j.phase() == Phase::CONNECTING);
    j.update();

    // Retry immediately. A peer opening its own channel wins the race.
    rejectPosts = deferCallbacks = true;
    nowMs += 900;
    j.update();
    CHECK(!pendingCount && slot.awaitingData && postAttempts == 2);
    rejectPosts = false;
    j.update();
    CHECK(pendingCount == 1 && pending[0].fn == completeData);
    CHECK(openChannel(0, true));
    flushCallbacks();
    j.update();
    sendButton(0, false);
    j.update();
    CHECK(j.connected());

    // Valid input cancels a refused idle timeout. Further silence retries it.
    rejectPosts = deferCallbacks = true;
    nowMs += 6500;
    j.update();
    CHECK(j.connected() && !pendingCount && postAttempts == 4);
    rejectPosts = false;
    sendButton(0, true);
    j.update();
    j.update();
    CHECK(j.button1() && !pendingCount && postAttempts == 4);
    rejectPosts = true;
    nowMs += 6500;
    j.update();
    CHECK(j.connected() && !pendingCount && postAttempts == 5);
    rejectPosts = false;
    j.update();
    CHECK(pendingCount == 1 && pending[0].fn == expireSession);
    flushCallbacks();
    CHECK(j.update() && j.phase() == Phase::SEARCHING);

    // The opening timeout takes precedence over an overdue data-channel open.
    CHECK(openChannel(0, false) && j.update());
    j.update();
    rejectPosts = deferCallbacks = true;
    nowMs += 8500;
    j.update();
    CHECK(!pendingCount && postAttempts == 7 && slot.status == Phase::CONNECTING);
    rejectPosts = false;
    j.update();
    CHECK(pendingCount == 1 && pending[0].fn == expireOpening);
    flushCallbacks();
    CHECK(j.update() && j.phase() == Phase::SEARCHING);

    // A manual disconnect survives CONNECTING -> CONNECTED for the same pad.
    CHECK(openChannel(0, false) && j.update());
    rejectPosts = deferCallbacks = true;
    j.disconnect();
    CHECK(!pendingCount && postAttempts == 9 && slot.status == Phase::CONNECTING);
    CHECK(openChannel(0, true) && j.update());
    rejectPosts = false;
    j.update();
    j.update();
    CHECK(pendingCount == 1 && pending[0].fn == expireSession);
    flushCallbacks();
    CHECK(j.update() && j.phase() == Phase::SEARCHING);

    // It must never carry over to another generation in that slot.
    CHECK(openChannel(0, false) && openChannel(0, true) && j.update());
    sendButton(0, false);
    j.update();
    rejectPosts = deferCallbacks = true;
    j.disconnect();
    CHECK(j.connected() && !pendingCount && postAttempts == 11);
    cb->disconnected(dataId(0), true);
    rejectPosts = false;
    CHECK(openChannel(0, false) && openChannel(0, true) && j.update());
    sendButton(0, false);
    j.update();
    CHECK(j.connected() && !pendingCount && postAttempts == 11);
    return 0;
}

bool tick() {
    nowMs += 8;
    return speakers[0]->tick();
}

int exerciseQueue() {
    auto& j = pads[0];
    auto& slot = slots[0];
    auto& out = slot.outputs;
    const auto& report = lastReport[0];
    miniIndex = N;
    addresses[0][5] = 1;
    deferCallbacks = true;
    CHECK(j.begin() && !cb && pendingCount == 1 && radio == Radio::STARTING);
    CHECK(!j.update() && !cb && postAttempts == 1);
    flushCallbacks();
    CHECK(cb && radio == Radio::READY && j.update() && j.phase() == Phase::SEARCHING);

    // Rejected discovery work must be retried once, never run inline.
    char name[] = "Wireless Controller";
    esp_bt_gap_cb_param_t::Prop prop{ESP_BT_GAP_DEV_PROP_BDNAME, sizeof(name), name};
    esp_bt_gap_cb_param_t seen{};
    seen.disc_res.bda[5] = 19;
    seen.disc_res.prop = &prop;
    seen.disc_res.num_prop = 1;
    gapClassic(ESP_BT_GAP_DISC_RES_EVT, &seen);
    const auto generation = slot.generation.load();
    rejectPosts = deferCallbacks = true;
    j.update();
    CHECK(postAttempts == 2 && !pendingCount && outgoing == Request::SEEN);
    CHECK(slot.generation == generation && slot.status == Phase::SEARCHING);
    rejectPosts = false;
    j.update();
    j.update();
    CHECK(postAttempts == 3 && pendingCount == 1 && outgoing == Request::SCHEDULED);
    flushCallbacks(); // The stub rejects outbound connections.
    CHECK(outgoing == Request::NONE && slot.generation == generation + 1);

    CHECK(openChannel(0, false) && openChannel(0, true));
    j.update();
    sendButton(0, false);
    j.update();
    CHECK(j.connected() && j.model() == Model::PS4);
    j.autoRGB(false);
    rejectPosts = deferCallbacks = true;
    CHECK(!j.requestExtendedReport() && !extendedRequests && !pendingCount);
    rejectPosts = false;
    CHECK(j.requestExtendedReport() && !extendedRequests && pendingCount == 1);
    flushCallbacks();
    CHECK(extendedRequests == 1);

    // One retry must carry the latest color and motor state.
    rejectPosts = deferCallbacks = true;
    CHECK(j.setRGB(10, 20, 30) && j.vibrate(80, 40, 100));
    j.update();
    CHECK(!tx[0] && !pendingCount && out.dirty && !out.scheduled);
    rejectPosts = false;
    j.update();
    CHECK(j.setRGB(9, 8, 7));
    j.update();
    CHECK(!tx[0] && pendingCount == 1 && out.scheduled);
    flushCallbacks();
    CHECK(tx[0] == 1 && !out.dirty && !out.scheduled && report[7] == 40 && report[8] == 80);
    CHECK(report[9] == 9 && report[10] == 8 && report[11] == 7);
    rejectPosts = true;
    CHECK(!j.stopVibration() && tx[0] == 1 && out.dirty && !out.scheduled);
    rejectPosts = false;
    j.update();
    CHECK(tx[0] == 2 && !report[7] && !report[8]);
    CHECK(j.vibrate(90, 60, 50));
    j.update();
    CHECK(tx[0] == 3 && report[7] == 60 && report[8] == 90);
    rejectPosts = true;
    nowMs += 51;
    timers[0].args.callback(timers[0].args.arg);
    CHECK(tx[0] == 3 && out.dirty && !out.scheduled && !j.leftMotor());
    rejectPosts = false;
    j.update();
    CHECK(tx[0] == 4 && !report[7] && !report[8]);

    // A refused speaker ticket can be retried next tick, without the legacy
    // 40 ms timeout. No rejected pair may advance the sequence number.
    rejectPosts = true;
    CHECK(j.tone(880, 200) && tick() && tx[0] == 4 && !out.streaming);
    rejectPosts = false;
    CHECK(tick() && tx[0] == 5 && out.streaming && lastLength[0] == 79);
    for (int i = 0; i < 5; ++i) tick();
    CHECK(tx[0] == 7 && lastLength[0] == 335 && report[79] == 2);
    rejectPosts = true;
    CHECK(tick() && tx[0] == 7 && j.toneActive());
    rejectPosts = false;
    CHECK(tick() && tx[0] == 8 && report[79] == 4);
    CHECK(tick() && tx[0] == 9 && report[79] == 6);
    rejectPosts = true;
    CHECK(j.noTone() && tick() && tx[0] == 9);
    rejectPosts = false;
    CHECK(tick() && tx[0] == 10 && !out.streaming && !tick());

    // A pending request from an old connection cannot use a recycled CID.
    deferCallbacks = true;
    CHECK(j.requestExtendedReport() && pendingCount == 1);
    cb->disconnected(dataId(0), true);
    CHECK(openChannel(0, false) && openChannel(0, true));
    flushCallbacks();
    CHECK(extendedRequests == 1 && slot.status == Phase::CONNECTED);
    return 0;
}
} // namespace

int main(int argc, char** argv) {
    const char* scenario = argc == 1 ? "dispatch" : argv[1];
    int error;
    if (!strcmp(scenario, "dispatch")) error = exerciseQueue();
    else if (!strcmp(scenario, "retry")) error = retrySession();
    else if (!strcmp(scenario, "missing")) error = failedRegistration(true);
    else if (!strcmp(scenario, "full")) error = failedRegistration(false);
#if ES_JOY_TCQI
    else if (!strcmp(scenario, "events")) error = failedBleQueue(2);
    else if (!strcmp(scenario, "reports")) error = failedBleQueue(3);
#endif
    else return 1;
    printf("BTU IDF %d.%d %s total=%u error=%d\n", ESP_IDF_VERSION_MAJOR, ESP_IDF_VERSION_MINOR,
           scenario, total, error);
    return error != 0;
}
