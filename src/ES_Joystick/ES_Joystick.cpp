#include "core/Support.h"
#if ES32LAB_HAS_JOYSTICK

#include "ES_Joystick.h"
#include "transport/Session.h"
#if ES_JOY_CALIBRATION
#include "core/CalibrationStore.h"
#endif

using namespace esjoy::detail;

bool ES_Joystick::begin(Print* diagnostics) {
    if (player_) return phase_ != Phase::ERROR;
    log_ = diagnostics;
    if (radio == Radio::ERROR || (!ES_JOY_PS4 && !ES_JOY_MINI && !ES_JOY_TCQI)) {
        phase_ = Phase::ERROR;
        return false;
    }
    for (uint8_t i = 0; i < kSlots; ++i) {
        auto& v = slots[i];
        if (v.queue) continue;
        v.queue = xQueueCreate(queueCapacity(), sizeof(Packet));
        if (!v.queue) break;
        v.player = player_ = i + 1;
        v.status = Phase::SEARCHING;
        break;
    }
    if (!player_) {
        phase_ = Phase::ERROR;
        return false;
    }

    if (!initializeRadio(diagnostics)) {
        auto& slot = slots[player_ - 1];
        slot.status = Phase::STOPPED;
        vQueueDelete(slot.queue);
        slot.queue = nullptr;
        slot.player = player_ = 0;
        phase_ = Phase::ERROR;
        return false;
    }
    return true;
}

void ES_Joystick::playerColor(uint8_t r, uint8_t g, uint8_t b) {
    color_ = {r, g, b};
    customColor_ = true;
#if ES_JOY_RGB && ES_JOY_PS4
    if (automatic_ && connected() && model() == Model::PS4) scheduleRGB();
#endif
}
void ES_Joystick::resetPlayerColor() {
    customColor_ = false;
#if ES_JOY_RGB && ES_JOY_PS4
    if (automatic_ && connected() && model() == Model::PS4) scheduleRGB();
#endif
}
bool ES_Joystick::setRGB(uint8_t r, uint8_t g, uint8_t b, uint8_t format) {
#if ES_JOY_RGB && ES_JOY_PS4
    if (format > 3 || !acceptsOutputs()) return false;
    target_ = {r, g, b};
    format_ = format;
    sends_ = 1;
    rgbDelay_ = 0;
    return true;
#else
    (void)r;
    (void)g;
    (void)b;
    (void)format;
    return false;
#endif
}

bool ES_Joystick::update() {
    const Poll result = poll();
    return result == Poll::Session || result == Poll::Changed;
}

ES_Joystick::Poll ES_Joystick::poll() {
    previousButtons_ = input().buttons;
    previousDirections_ = input().directions;
    if (!player_ || phase_ == Phase::ERROR) return Poll::Idle;
    if (radio == Radio::ERROR) {
        servicePairings();
        clearInput();
        phase_ = Phase::ERROR;
        return Poll::Session;
    }
    if (radio != Radio::READY) return Poll::Idle;
    if (player_ == 1) updateDiscovery();
    auto& linkHid = slots[player_ - 1];
    auto& generation = linkHid.generation;
    auto& linkStatus = linkHid.status;
    auto& awaitingData = linkHid.awaitingData;
    const auto queue = linkHid.queue;
    const uint32_t session = generation.load();
    const Phase current = linkStatus.load();
    // Classic teardown invalidates the generation before publishing SEARCHING.
    // Never pair that new generation with the outgoing CONNECTED phase.
    if (linkHid.closing || session != generation.load() || current != linkStatus.load())
        return Poll::Idle;
    if (current == Phase::SEARCHING && phase_ == current) generation_ = session;
    auto enterPhase = [&](Phase next) {
        // A refused post belongs to this session only. A manual disconnect
        // still applies when the same controller has just finished connecting.
        if (session != generation_ || retry_ != Retry::Disconnect) retry_ = Retry::None;
        generation_ = session;
        phase_ = next;
        clearInput();
#if ES_JOY_TCQI
        if (&linkHid == bleSlot && next == Phase::CONNECTED) {
            // An idle TCQI may send no input after opening the HID session.
            profiles_.current.model = Model::TCQI;
        }
#endif
        reportInterval_.resetMillis();
        packets_ = 0;
        deviceId_ = 0;
        waitingForChannel_ = false;
#if ES_JOY_RGB && ES_JOY_PS4
        // The transport clears the shared frame as it closes the old session.
        sends_ = 0;
        hidType_ = 0;
#endif
        timeout_.resetMillis();
        if (log_) log_->printf("J%u %s\n", player_, status());
        return Poll::Session;
    };
    if (current != phase_ || session != generation_) return enterPhase(current);
    if (current == Phase::SEARCHING) return Poll::Idle;
    auto* token = makeToken(player_, session);
    if (retry_ == Retry::Disconnect) {
        if (postToBluetooth(expireSession, token)) retry_ = Retry::None;
        return Poll::Idle;
    }
    if (current == Phase::CONNECTING) {
#if ES_JOY_TCQI
        if (&linkHid == bleSlot) return Poll::Idle;
#endif
        if (awaitingData && !waitingForChannel_) {
            waitingForChannel_ = true;
            secondChannel_.resetMillis();
        }
        // Initial Mini authentication may take almost eight seconds.
        const uint32_t limit = linkHid.hint == Model::MINI ? 12000u : 8500u;
        if (retry_ == Retry::OpeningTimeout || timeout_.intervalMillis(limit)) {
            retry_ = postToBluetooth(expireOpening, token) ? Retry::None : Retry::OpeningTimeout;
        } else if (awaitingData && waitingForChannel_ &&
                   (retry_ == Retry::OpenData || secondChannel_.intervalMillis(900))) {
            retry_ = postToBluetooth(completeData, token) ? Retry::None : Retry::OpenData;
        }
        return Poll::Idle;
    }
    if (current != Phase::CONNECTED) return Poll::Idle;
#if ES_JOY_PS4_OUTPUTS
    if (model() == Model::PS4) processOutputs();
#endif
    Packet packet;
    bool received;
#if ES_JOY_TCQI
    if (&linkHid == bleSlot) {
        packet.session = session;
        received = ble.read(packet.bytes, packet.length);
    } else
#endif
        received = xQueueReceive(queue, &packet, 0) == pdTRUE;
    if (linkHid.closing || generation.load() != session || linkStatus.load() != current)
        return Poll::Idle;

    const Model hint = linkHid.hint.load();
    const auto previous = input();
    bool valid = false;
    if (received && packet.session == session) {
        const uint32_t dt = reportInterval_.stopwatchStopMillis();
        reportInterval_.resetMillis();
        valid = profiles_.receive(hint, packet.bytes, packet.length, dt);
    }
    if (!valid) {
        if (hint == Model::TCQI) {
            if (received && log_) log_->printf("TCQI ignorado n=%u\n", packet.length);
            return received ? Poll::Skipped : Poll::Idle;
        }
        // The Mini can stay silent until the first input and whenever idle.
        // The PS4 sends reports continuously.
        const uint32_t limit =
            packets_ ? (hint == Model::PS4 ? 6500u : 0u) : (hint == Model::MINI ? 60000u : 8500u);
        if (limit && (retry_ == Retry::IdleTimeout || timeout_.intervalMillis(limit)))
            retry_ = postToBluetooth(expireSession, token) ? Retry::None : Retry::IdleTimeout;
        return received ? Poll::Skipped : Poll::Idle;
    }
    retry_ = Retry::None;
    timeout_.resetMillis();
#if ES_JOY_CALIBRATION
    captureAxes(packet.bytes);
#endif
#if ES_JOY_RGB && ES_JOY_PS4
    if (model() == Model::PS4 && hidType_ != packet.bytes[0]) {
        hidType_ = packet.bytes[0];
        if (packets_ && log_) log_->printf("J%u HID=%02X n=%u\n", player_, hidType_, packet.length);
    }
    if (!packets_ && automatic_ && model() == Model::PS4) scheduleRGB();
#endif
    if (!packets_ && model() != Model::TCQI) {
#if ES_JOY_CALIBRATION
        deviceId_ = linkHid.remember(model(), session, identity_);
        loadCalibration();
#else
        deviceId_ = linkHid.remember(model(), session);
#endif
        if (log_)
            log_->printf("J%u Ativo #%02u %s HID=%02X n=%u sessao=%lu\n", player_, deviceId_, name(),
                         packet.bytes[0], packet.length, (unsigned long)session);
    }
#if ES_JOY_CALIBRATION
    if (adjusted_) applyCalibration(false);
#endif
    ++packets_;
    if (linkHid.closing || session != generation.load() || linkStatus != Phase::CONNECTED) {
        // An input decoded during teardown belongs to the old session. Publish
        // the loss once, even if its successor is already waiting.
        return enterPhase(Phase::SEARCHING);
    }
#if ES_JOY_BATTERY && ES_JOY_PS4
    // Only the validated 78-byte PS4 report includes battery status. Index
    // zero is the report ID (0x11), without the Bluetooth HID prefix.
    batteryStatus_ = model() == Model::PS4 && packet.length == 78
                         ? uint8_t(packet.bytes[32] & 0x1F)
                         : esjoy::ps4::kNoBatteryReport;
#endif
#if ES_JOY_MOTION && ES_JOY_PS4
    if (model() == Model::PS4) motion_.decode(packet.bytes, packet.length);
#endif
#if ES_JOY_MICROPHONE && ES_JOY_PS4
    if (model() == Model::PS4) updateJack(packet.bytes, packet.length);
#endif
#if ES_JOY_TOUCH && ES_JOY_PS4
    // Decode only reports accepted for this session. A moving contact alone
    // is an input change, independent of the physical button and calibration.
    if (model() == Model::PS4 && touch_.update(packet.bytes, packet.length))
        return Poll::Changed;
#endif
    return input().differs(previous) ? Poll::Changed : Poll::Same;
}

#if ES_JOY_PS4
bool ES_Joystick::requestExtendedReport() {
    if (!connected() || model() != Model::PS4) return false;
    return postToBluetooth([](void* token) {
        auto* slot = sessionFromToken(token);
        if (!slot || slot->hint != Model::PS4 || slot->status != Phase::CONNECTED ||
            !slot->control.cid) return;
        constexpr size_t room = 24;
        auto* packet = static_cast<Header*>(osi_calloc_func(sizeof(Header) + room + 2));
        if (!packet) return;
        packet->offset = room;
        packet->length = 2;
        uint8_t* p = reinterpret_cast<uint8_t*>(packet + 1) + room;
        p[0] = 0x43; // HID GET_REPORT, feature 0x02 (calibration)
        p[1] = 0x02;
        L2CA_DataWrite(slot->control.cid, packet);
    }, makeToken(player_, generation_));
}
#endif

void ES_Joystick::disconnect() {
#if ES_JOY_TCQI
    if (player_ && bleSlot == &slots[player_ - 1]) {
        if (generation_ == bleSlot->generation) ble.disconnect();
        return;
    }
#endif
    if (phase_ == Phase::CONNECTED || phase_ == Phase::CONNECTING)
        retry_ = postToBluetooth(expireSession, makeToken(player_, generation_))
                     ? Retry::None : Retry::Disconnect;
}
uint32_t ES_Joystick::rejected() const {
    return rejections.load();
}
uint32_t ES_Joystick::dropped() const {
    return player_ ? slots[player_ - 1].drops.load() : 0;
}
size_t ES_Joystick::queueCount() const {
    if (!player_) return 0;
    const auto& slot = slots[player_ - 1];
#if ES_JOY_TCQI
    if (&slot == bleSlot) return ble.reportCount();
#endif
    return uxQueueMessagesWaiting(slot.queue);
}
size_t ES_Joystick::queuePeak() const {
    if (!player_) return 0;
    const auto& slot = slots[player_ - 1];
    const unsigned high = slot.peak.load();
#if ES_JOY_TCQI
    if (&slot == bleSlot) {
        const unsigned current = ble.reportPeak();
        if (current > high) return current;
    }
#endif
    return high;
}
const char* ES_Joystick::name() const {
    return modelLabel(model());
}
const char* ES_Joystick::status() const {
    switch (phase()) {
        case Phase::SEARCHING:
            return "Procurando...";
        case Phase::CONNECTING:
            return "Conectando...";
        case Phase::IDENTIFYING:
            return player_ && slots[player_ - 1].hint == Model::MINI ? "Toque X no Mini"
                                                                     : "Identificando";
        case Phase::CONNECTED:
            return "Conectado";
        case Phase::ERROR:
            return "Erro Bluetooth";
        default:
            return "Iniciando...";
    }
}

#if ES_JOY_CALIBRATION
void ES_Joystick::captureAxes(const uint8_t* report) {
    const auto& state = profiles_.current;
    raw_ = RawAxes{};
#if ES_JOY_MINI
    if (state.model == Model::MINI && report[0] == 4 && state.mode == Mode::GAME) {
        raw_.count = 2;
        raw_.x = report[1];
        raw_.y = report[2];
        raw_.hat = report[5] & 15;
    }
#endif
#if ES_JOY_PS4
    if (state.model == Model::PS4) {
        // The profile already validated the length and type of this report.
        const uint8_t* axes = report + (report[0] == 1 ? 1 : 3);
        raw_.count = 4;
        raw_.x = axes[0];
        raw_.y = axes[1];
        raw_.rx = axes[2];
        raw_.ry = axes[3];
        raw_.hat = axes[4] & 15;
        const uint8_t trigger[] = {state.l2, state.r2};
        for (unsigned i = 0; i < 2; ++i) {
            // Some clones jump straight to 255, then emit a ramp on release.
            // Compare with the first intermediate level of a single press.
            if (evidence_[i] != Capability::UNKNOWN) continue;
            const uint8_t value = trigger[i];
            uint8_t& first = intermediate_[i];
            if (value <= 3) first = 0;
            else if (!packets_ || value >= 252) first = 255; // Wait for rest.
            else if (!first) first = value;
            else if (int(value) >= int(first) + 16) evidence_[i] = Capability::CONFIRMED;
        }
    }
#endif
}

void ES_Joystick::applyCalibration(bool synchronize) {
    // Keep the profile's physical state separate, especially for Mini KEY.
    adjustedInput_ = profiles_.current;
    calibration_.apply(adjustedInput_, raw_);
    if (synchronize) {
        previousButtons_ = input().buttons;
        previousDirections_ = input().directions;
    }
}

bool ES_Joystick::currentDevice() const {
    if (!player_ || !connected() || (model() != Model::PS4 && model() != Model::MINI)) return false;
    const auto& slot = slots[player_ - 1];
    return !slot.closing && slot.status == Phase::CONNECTED && slot.generation == generation_;
}

bool ES_Joystick::setCalibration(const Calibration& value) {
    if (!currentDevice() || !value.valid()) return false;
    calibration_ = value;
    loaded_ = false;
    adjusted_ = true;
    applyCalibration(true);
    return true;
}

bool ES_Joystick::setDeadZone(uint8_t radius) {
    if (!raw_.count) return false;
    auto next = calibration_;
    next.x.deadZone = next.y.deadZone = radius;
    if (raw_.count == 4) next.rx.deadZone = next.ry.deadZone = radius;
    return setCalibration(next);
}

void ES_Joystick::resetCalibration() {
    if (!currentDevice()) return;
    calibration_ = Calibration{};
    adjusted_ = loaded_ = false;
    previousButtons_ = input().buttons;
    previousDirections_ = input().directions;
}

void ES_Joystick::loadCalibration() {
    for (auto b : identity_) {
        if (!b) continue;
        loaded_ = adjusted_ = CalibrationStore(identity_).load(profiles_.current.model, calibration_);
        return;
    }
}

bool ES_Joystick::saveCalibration() {
    if (!currentDevice()) return false;
    for (auto b : identity_) {
        if (!b) continue;
        if (!CalibrationStore(identity_).save(model(), calibration_)) return false;
        loaded_ = true;
        return true;
    }
    return false;
}

bool ES_Joystick::eraseCalibration() {
    if (!currentDevice()) return false;
    for (auto b : identity_) {
        if (!b) continue;
        if (!CalibrationStore(identity_).erase()) return false;
        resetCalibration();
        return true;
    }
    return false;
}

ES_Joystick::Capability ES_Joystick::capability(Feature feature) const {
    if (!connected() || model() == Model::AUTO) return Capability::UNKNOWN;
    if (feature == Feature::LEFT_STICK) {
        if (model() == Model::MINI && !modeConfirmed()) return Capability::UNKNOWN;
        return raw_.count ? Capability::CONFIRMED : Capability::UNAVAILABLE;
    }
    if (feature == Feature::RIGHT_STICK)
        return raw_.count == 4 ? Capability::CONFIRMED : Capability::UNAVAILABLE;
    if (feature > Feature::SPEAKER) return Capability::UNKNOWN;
    if (model() != Model::PS4) return Capability::UNAVAILABLE;
    return evidence_[unsigned(feature) - unsigned(Feature::ANALOG_L2)];
}

bool ES_Joystick::setCapability(Feature feature, Capability state) {
    if (!currentDevice() || model() != Model::PS4 || feature < Feature::ANALOG_L2 ||
        feature > Feature::SPEAKER || state > Capability::UNAVAILABLE) return false;
    unsigned index = unsigned(feature) - unsigned(Feature::ANALOG_L2);
    evidence_[index] = state;
    if (index < 2) intermediate_[index] = 255; // Re-arm at rest.
    return true;
}
#endif

#endif // ES32LAB_HAS_JOYSTICK
