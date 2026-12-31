#pragma once

#include <Arduino.h>
#define ES_JOYSTICK_VERSION "0.26.0"
#include <ES_TimeInterval/ES_TimeInterval.h>
#include "core/Config.h"
#include "core/PlayerColor.h"
#include "core/Profiles.h"
#if ES_JOY_BATTERY && ES_JOY_PS4
#include "controllers/PS4/Battery.h"
#endif
#if ES_JOY_MOTION && ES_JOY_PS4
#include "controllers/PS4/Motion.h"
#endif
#if ES_JOY_TOUCH && ES_JOY_PS4
#include "controllers/PS4/Touchpad.h"
#endif
#if ES_JOY_CALIBRATION
#include "core/Calibration.h"
#endif

// Use one persistent instance per player. Call begin() and poll all
// players from the same task. They share one Bluetooth radio.
class ES_Joystick {
public:
    using Model = esjoy::Model;
    using Mode = esjoy::Mode;
    using InputState = esjoy::InputState;
    using Color = esjoy::PlayerColor;
#if ES_JOY_BATTERY && ES_JOY_PS4
    using Battery = esjoy::ps4::Battery;
    /** @brief Read the PS4 battery and cable status after update() or updateBatch().
     * | Consulte o estado da bateria e do cabo do PS4 após update() ou updateBatch().
     * @return A snapshot. Check available() before using percent.
     * | Uma cópia da leitura. Confira available() antes de usar percent.
     */
    Battery battery() const { return esjoy::ps4::decodeBattery(batteryStatus_); }
    /** @brief Estimated PS4 battery percentage, or -1 if unavailable.
     * | Carga estimada do PS4 em porcentagem ou -1 se a leitura estiver indisponível.
     * Read even when update() returns false. | Leia mesmo quando update() retornar false.
     */
    int batteryLevel() const { return battery().percent; }
#endif
#if ES_JOY_MOTION && ES_JOY_PS4
    using Motion = esjoy::Motion;
    // Sample after polling. Motion alone does not generate button/input changes.
    const Motion& motion() const { return motion_; }
#endif
#if ES_JOY_PS4
    // Optional, read-only request for PS4 controllers sending basic reports.
    bool requestExtendedReport();
#endif
#if ES_JOY_MICROPHONE && ES_JOY_PS4
    struct MicrophoneStatus {
        bool headphones = false, plugged = false, active = false;
        uint8_t level = 0, peak = 0; // Relative SBC activity, 0..100. Not dB.
        uint32_t frames = 0, invalid = 0;
    };
    // Explicit 15 s test of a headset microphone. Keep polling. No recordings.
    bool startMicrophoneTest() { return !toneActive() && setMicrophoneTest(true); }
    bool stopMicrophoneTest() { return setMicrophoneTest(false); }
    MicrophoneStatus microphone() const;
#endif
#if ES_JOY_TOUCH && ES_JOY_PS4
    using TouchPoint = esjoy::TouchPoint;
    using Touchpad = esjoy::Touchpad;
    // Scan both slots even for a single contact. The second may outlive the first.
    const Touchpad& touch() const { return touch_; }
#endif
#if ES_JOY_CALIBRATION
    using RawAxes = esjoy::RawAxes;
    using Calibration = esjoy::Calibration;
    using AxisCalibration = esjoy::AxisCalibration;
    using CalibrationSampler = esjoy::CalibrationSampler;
    enum class Feature : uint8_t {
        LEFT_STICK, RIGHT_STICK, ANALOG_L2, ANALOG_R2, RGB, VIBRATION, SPEAKER
    };
    enum class Capability : uint8_t { UNKNOWN, CONFIRMED, UNAVAILABLE };

    // Only explicitly saved adjustments follow a Classic device across sessions.
    const RawAxes& rawAxes() const { return raw_; }
    const Calibration& calibration() const { return calibration_; }
    bool setCalibration(const Calibration& value);
    bool setDeadZone(uint8_t radius);
    void resetCalibration();
    bool saveCalibration();
    bool eraseCalibration();
    bool calibrationLoaded() const { return loaded_; }

    // The profile exposes input channels. Outputs need a physical check.
    Capability capability(Feature feature) const;
    bool setCapability(Feature feature, Capability state);
#endif

    enum class Phase : uint8_t { STOPPED, SEARCHING, CONNECTING, IDENTIFYING, CONNECTED, ERROR };
    enum class DiscoveryMode : uint8_t { NORMAL, ECONOMY };
    enum class BatchEvent : uint8_t { SESSION, REPORT };
    enum Direction : uint8_t {
        UP = esjoy::input::kUp,
        DOWN = esjoy::input::kDown,
        LEFT = esjoy::input::kLeft,
        RIGHT = esjoy::input::kRight
    };
    enum Button : uint16_t {
        BUTTON_BOTTOM = esjoy::input::kBottomButton,
        BUTTON_RIGHT = esjoy::input::kRightButton,
        BUTTON_LEFT = esjoy::input::kLeftButton,
        BUTTON_TOP = esjoy::input::kTopButton,
        START = esjoy::input::kStart,
        L1 = 32,
        R1 = 64,
        L2 = 128,
        R2 = 256,
        SHARE = 512,
        L3 = 1024,
        R3 = 2048,
        PS_BUTTON = 4096,
        TOUCHPAD = 8192,
        BUTTON1 = BUTTON_BOTTOM,
        BUTTON2 = BUTTON_RIGHT,
        BUTTON3 = BUTTON_LEFT,
        BUTTON4 = BUTTON_TOP
    };

    ES_Joystick() = default;
    ES_Joystick(const ES_Joystick&) = delete;
    ES_Joystick& operator=(const ES_Joystick&) = delete;

    bool begin(Print* diagnostics = nullptr);
    // Poll even during discovery. Returns true on a session, mode or input change.
    bool update();
    // Consume at most maxReports raw packets without waiting. Each valid report,
    // including a repeated state, is delivered synchronously in FIFO order.
    // Read edges inside the callback. Do not poll recursively. A session boundary
    // clears input, emits SESSION and ends the batch. Only REPORT counts here.
    template <class Handler>
    size_t updateBatch(size_t maxReports, Handler&& onEvent) {
        size_t delivered = 0;
        const ES_Joystick& pad = *this;
        for (size_t i = 0; i < maxReports; ++i) {
            const Poll result = poll();
            if (result == Poll::Idle) break;
            if (result == Poll::Session) {
                onEvent(pad, BatchEvent::SESSION);
                break;
            }
            if (result == Poll::Skipped) continue;
            onEvent(pad, BatchEvent::REPORT);
            ++delivered;
        }
        return delivered;
    }
    // Shared by all players. Use the polling task, even before begin().
    // Pause stops active searches asynchronously. Keep polling to service
    // existing sessions and incoming connections from known Classic pads.
    static void pauseDiscovery();
    static void resumeDiscovery();
    static bool discoveryPaused();
    static bool discoveryActive();
    static void setDiscoveryMode(DiscoveryMode mode);
    static DiscoveryMode discoveryMode();

    // End this session without erasing the bond. A controller may reconnect.
    void disconnect();

    // IDs belong to the controller registry, not to players. A blocked entry
    // survives forget() until explicitly released, even without a bond.
    struct Pairing {
        uint8_t id = 0;
        Model model = Model::AUTO;
        uint8_t player = 0;
        bool registered = false;
        bool blocked = false;
    };
    enum class PairingStatus : uint8_t { IDLE, BUSY, DONE, ERROR };
    static constexpr uint8_t pairingCapacity() { return 24; }
    static bool pairing(uint8_t id, Pairing& out);
    uint8_t pairingId() const;
    // A true return accepts a request. Keep polling J1 until DONE or ERROR.
    static PairingStatus pairingStatus();
    bool forget();
    static bool forget(uint8_t id);
    static bool forgetAll();
    bool block();
    static bool block(uint8_t id);
    bool unblock();
    static bool unblock(uint8_t id);
    bool connected() const { return phase() == Phase::CONNECTED; }
    Phase phase() const {
        return phase_ == Phase::CONNECTED && !packets_ && model() != Model::TCQI ? Phase::IDENTIFYING
                                                                                 : phase_;
    }
    const char* status() const;
    const char* name() const;
    Model model() const { return input().model; }
    Mode mode() const { return input().mode; }
    bool modeConfirmed() const { return input().confirmed; }
    uint8_t player() const { return player_; }
    uint8_t deviceId() const { return deviceId_; }

    const InputState& input() const {
#if ES_JOY_CALIBRATION
        if (adjusted_) return adjustedInput_;
#endif
        return profiles_.current;
    }
    int x() const { return input().x; }
    int y() const { return input().y; }
    bool direction(Direction d) const { return (input().directions & d) != 0; }
    bool up() const { return direction(UP); }
    bool down() const { return direction(DOWN); }
    bool left() const { return direction(LEFT); }
    bool right() const { return direction(RIGHT); }

    bool pressed(Button button) const { return (input().buttons & button) != 0; }
    bool button1() const { return pressed(BUTTON1); }
    bool button2() const { return pressed(BUTTON2); }
    bool button3() const { return pressed(BUTTON3); }
    bool button4() const { return pressed(BUTTON4); }
    bool start() const { return pressed(START); }

    // Read these transitions before the next update(). Disconnecting clears the
    // state without generating synthetic release events.
    bool justPressed(Button b) const { return pressed(b) && !(previousButtons_ & b); }
    bool justReleased(Button b) const { return !pressed(b) && (previousButtons_ & b); }
    bool justPressed(Direction d) const { return direction(d) && !(previousDirections_ & d); }
    bool justReleased(Direction d) const { return !direction(d) && (previousDirections_ & d); }

    // A player color belongs to the slot and survives reconnection.
    Color playerColor() const { return customColor_ ? color_ : Color::defaultFor(player_); }
    void playerColor(uint8_t r, uint8_t g, uint8_t b);
    void resetPlayerColor();
    void autoRGB(bool enabled);
    bool autoRGB() const { return automatic_; }
    // A manual request affects only the current session and leaves the slot color intact.
    bool setRGB(uint8_t r, uint8_t g, uint8_t b, uint8_t format = 0);

    // Independent 0..255 motors. Zero duration or two zeroes requests a stop.
    // True means accepted locally. The controller may lack working motors.
    bool vibrate(uint8_t left, uint8_t right, uint16_t durationMs = 300);
    bool stopVibration();
    uint8_t leftMotor() const;
    uint8_t rightMotor() const;

    // Non-blocking PS4 speaker. A new request replaces this player's tone.
    // 100..4000 Hz, 1..2000 ms. True means accepted locally.
    bool tone(uint16_t frequencyHz, uint16_t durationMs);
    bool noTone();
    bool toneActive() const;

    uint32_t packets() const { return packets_; }
    uint32_t rejected() const;
    uint32_t dropped() const;
    // Current queue occupancy and highest observed occupancy for this player.
    size_t queueCount() const;
    size_t queuePeak() const;
    static constexpr size_t queueCapacity() { return esjoy::kReportCapacity; }

private:
    enum class Poll : uint8_t { Idle, Skipped, Session, Same, Changed };
    Poll poll();
    bool customColor_ = false, automatic_ = ES_JOY_RGB && ES_JOY_PS4;
    Color color_{};
#if ES_JOY_PS4_OUTPUTS
    void processOutputs();
    bool acceptsOutputs() const;
#endif
#if ES_JOY_RGB && ES_JOY_PS4
    void scheduleRGB();
    Color target_{};
    uint8_t sends_ = 0, hidType_ = 0, format_ = 0;
    uint16_t rgbDelay_ = 0;
    ES_TimeInterval rgbTimer_;
#endif
    esjoy::Profiles profiles_;
#if ES_JOY_BATTERY && ES_JOY_PS4
    uint8_t batteryStatus_ = esjoy::ps4::kNoBatteryReport;
#endif
#if ES_JOY_MOTION && ES_JOY_PS4
    Motion motion_;
#endif
#if ES_JOY_MICROPHONE && ES_JOY_PS4
    bool setMicrophoneTest(bool enabled);
    void updateJack(const uint8_t* report, size_t length);
    uint8_t jackCandidate_ = 0, jack_ = 0;
    ES_TimeInterval jackTimer_;
#endif
#if ES_JOY_TOUCH && ES_JOY_PS4
    Touchpad touch_;
#endif
#if ES_JOY_CALIBRATION
    Calibration calibration_;
    RawAxes raw_;
    InputState adjustedInput_;
    uint8_t identity_[6]{};
    bool adjusted_ = false, loaded_ = false;
    // L2, R2, RGB, vibration and speaker. Session evidence is never shared.
    Capability evidence_[5]{};
    uint8_t intermediate_[2]{};
    void captureAxes(const uint8_t* report);
    void applyCalibration(bool synchronize);
    bool currentDevice() const;
    void loadCalibration();
#endif
    uint16_t previousButtons_ = 0;
    uint8_t previousDirections_ = 0;

    void clearInput() {
        profiles_.reset();
#if ES_JOY_BATTERY && ES_JOY_PS4
        batteryStatus_ = esjoy::ps4::kNoBatteryReport;
#endif
#if ES_JOY_MOTION && ES_JOY_PS4
        motion_.reset();
#endif
#if ES_JOY_MICROPHONE && ES_JOY_PS4
        jackCandidate_ = jack_ = 0;
#endif
#if ES_JOY_TOUCH && ES_JOY_PS4
        touch_.reset();
#endif
#if ES_JOY_CALIBRATION
        calibration_ = Calibration{};
        raw_ = RawAxes{};
        adjusted_ = loaded_ = false;
        for (auto& b : identity_) b = 0;
        for (auto& item : evidence_) item = Capability::UNKNOWN;
        intermediate_[0] = intermediate_[1] = 0;
#endif
        previousButtons_ = 0;
        previousDirections_ = 0;
    }

    Phase phase_ = Phase::STOPPED;
    ES_TimeInterval timeout_, secondChannel_, reportInterval_;
    uint32_t generation_ = 0, packets_ = 0;
    bool waitingForChannel_ = false;
    uint8_t deviceId_ = 0, player_ = 0;
    uint8_t lastBlock_ = 0, lastAddress_[6]{};
    enum class Retry : uint8_t { None, OpenData, OpeningTimeout, IdleTimeout, Disconnect };
    Retry retry_ = Retry::None;
    Print* log_ = nullptr;
};
