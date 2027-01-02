#include "status_led.h"

#ifdef ARDUINO
#include <Arduino.h>
#endif

namespace web {

namespace {

bool isBikeConnected(const smartfitness::StatusView& status) {
    if (status.input.bleSelected) return status.input.link == "connected";
    return status.state != smartfitness::RuntimeState::Disconnected;
}

}  // namespace

LedMode evaluateLedMode(const smartfitness::StatusView& status,
                        const NetworkStatus& network,
                        std::uint32_t nowMs) {
    if (nowMs >= kLedStartupGraceMs) {
        if (status.antOutput.enabled && (!status.antOutput.stick || !status.antOutput.error.empty())) {
            return LedMode::HardwareError;
        }
        if (network.mode != "sta") {
            return LedMode::WifiOffline;
        }
    }

    if (isBikeConnected(status)) {
        if (status.ftmsOutput.enabled && status.ftmsOutput.client) {
            return LedMode::BikeAndAppConnected;
        }
        return LedMode::BikeConnected;
    }

    if (status.input.bleSelected && status.input.link == "connecting") {
        return LedMode::BikeConnecting;
    }

    return LedMode::Standby;
}

RgbColor ledColorFor(LedMode mode, std::uint32_t nowMs) {
    switch (mode) {
        case LedMode::Standby:
            return {0, 0, 0};
        case LedMode::BikeConnecting:
            return ((nowMs / 400U) % 2U == 0U) ? RgbColor{0, 12, 36} : RgbColor{0, 0, 0};
        case LedMode::BikeConnected:
            return {0, 32, 0};
        case LedMode::BikeAndAppConnected:
            return {0, 28, 32};
        case LedMode::WifiOffline:
            return ((nowMs / 600U) % 2U == 0U) ? RgbColor{32, 20, 0} : RgbColor{0, 0, 0};
        case LedMode::HardwareError:
            return ((nowMs / 500U) % 2U == 0U) ? RgbColor{36, 0, 0} : RgbColor{0, 0, 0};
    }
    return {0, 0, 0};
}

#ifdef ARDUINO

void StatusLed::begin() {
    if (pin_ < 0) return;
    last_ = {0, 0, 0};
    initialized_ = true;
    neopixelWrite(static_cast<std::uint8_t>(pin_), 0, 0, 0);
}

void StatusLed::update(const smartfitness::StatusView& status,
                       const NetworkStatus& network,
                       std::uint32_t nowMs) {
    if (pin_ < 0) return;
    const RgbColor color = ledColorFor(evaluateLedMode(status, network, nowMs), nowMs);
    if (initialized_ && color == last_) return;
    last_ = color;
    initialized_ = true;
    neopixelWrite(static_cast<std::uint8_t>(pin_), color.r, color.g, color.b);
}

#endif  // ARDUINO

}  // namespace web
