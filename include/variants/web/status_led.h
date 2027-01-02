#pragma once

// Web variant: onboard WS2812 RGB status LED (GPIO 48 on Freenove FNK0099 /
// ESP32-S3-DevKitC-1 N16R8). Standby stays OFF to avoid lighting a dark room.
// Color evaluation logic is pure C++ (host tested).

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
    BikeConnecting,
    BikeConnected,
    BikeAndAppConnected,
    WifiOffline,
    HardwareError,
};

inline constexpr std::uint32_t kLedStartupGraceMs = 5000;

// Pure state evaluator (highest priority first).
LedMode evaluateLedMode(const smartfitness::StatusView& status,
                        const NetworkStatus& network,
                        std::uint32_t nowMs);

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
};

#endif  // ARDUINO

}  // namespace web
