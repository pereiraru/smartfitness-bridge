#pragma once

// Web variant: onboard WS2812 RGB status LED (GPIO 48 on Freenove FNK0099 /
// ESP32-S3-DevKitC-1 N16R8). Progression mirrors the live workout chain:
//   Standby            -> Off (no night glare)
//   Waiting/connecting -> Blue blink (400 ms)
//   Bike connected     -> Blue solid
//   Bike + HR          -> Yellow solid
//   Bike + HR + Garmin -> Green solid
//   + MyWhoosh/BLE app -> Green blink (450 ms)
//   Wi-Fi offline / AP -> Purple blink (600 ms)
//   ANT+ / HW error    -> Red blink (500 ms)
// Evaluation logic is pure C++ (host tested).

#include <cstdint>

#include "bridge_view_model.h"
#include "web_json.h"

namespace web {

struct RgbColor {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;

    bool operator==(const RgbColor& other) const {
        return r == other.r && g == other.g && b == other.b;
    }
    bool operator!=(const RgbColor& other) const { return !(*this == other); }
};

enum class LedMode : std::uint8_t {
    Standby,
    BikeWaiting,
    BikeConnected,
    BikeAndHr,
    AllConnected,
    AllWithApp,
    WifiOffline,
    HardwareError,
};

inline constexpr std::uint32_t kLedStartupGraceMs = 5000;

// Latches Garmin ANT+ session active for broadcast-only Free Ride sessions
// where antOutput.display times out after 5 s while the watch keeps listening.
void updateGarminSession(bool bikeConnected,
                         const smartfitness::AntOutputView& ant,
                         bool& sessionActive);

// Pure state evaluator (highest priority first).
LedMode evaluateLedMode(const smartfitness::StatusView& status,
                        const NetworkStatus& network,
                        std::uint32_t nowMs,
                        bool garminSessionActive = false);

// Pure color/blink pattern renderer (~12-15% brightness).
RgbColor ledColorFor(LedMode mode, std::uint32_t nowMs);

#ifdef ARDUINO

#ifndef SF_STATUS_LED_PIN
#define SF_STATUS_LED_PIN 48
#endif

class StatusLed {
public:
    explicit StatusLed(int pin = SF_STATUS_LED_PIN) : pin_(pin) {}
    void begin();
    void update(const smartfitness::StatusView& status,
                const NetworkStatus& network,
                std::uint32_t nowMs);

private:
    int pin_;
    RgbColor last_{0, 0, 0};
    bool initialized_ = false;
    bool garminSessionActive_ = false;
};

#endif  // ARDUINO

}  // namespace web
