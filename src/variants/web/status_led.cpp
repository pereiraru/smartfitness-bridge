#include "status_led.h"

#include <cstddef>

#ifdef ARDUINO
#include <Arduino.h>
#endif

namespace web {

namespace {

bool isBikeConnected(const smartfitness::StatusView& status) {
    if (status.input.bleSelected) return status.input.link == "connected";
    return status.state != smartfitness::RuntimeState::Disconnected;
}

bool isHrConnected(const smartfitness::StatusView& status) {
    const auto& hr = status.telemetry[static_cast<std::size_t>(smartfitness::Metric::HeartRate)];
    return hr.valid && hr.value > 0.0F;
}

}  // namespace

void updateGarminSession(bool bikeConnected,
                         const smartfitness::AntOutputView& ant,
                         bool& sessionActive) {
    if (!bikeConnected || !ant.enabled || !ant.open) {
        sessionActive = false;
    } else if (ant.display) {
        sessionActive = true;
    }
}

LedMode evaluateLedMode(const smartfitness::StatusView& status,
                        const NetworkStatus& network,
                        std::uint32_t nowMs,
                        bool garminSessionActive) {
    if (nowMs >= kLedStartupGraceMs) {
        if (status.antOutput.enabled && (!status.antOutput.stick || !status.antOutput.error.empty())) {
            return LedMode::HardwareError;
        }
        if (network.mode != "sta") {
            return LedMode::WifiOffline;
        }
    }

    if (isBikeConnected(status)) {
        const bool hr = isHrConnected(status);
        const bool garmin = status.antOutput.enabled && status.antOutput.open &&
                            (status.antOutput.display || garminSessionActive);
        const bool app = status.ftmsOutput.enabled && status.ftmsOutput.client;
        if (hr && garmin && app) return LedMode::AllWithApp;
        if (hr && garmin) return LedMode::AllConnected;
        if (hr) return LedMode::BikeAndHr;
        return LedMode::BikeConnected;
    }

    if (status.input.bleSelected && (status.input.link == "connecting" || status.input.scanning)) {
        return LedMode::BikeWaiting;
    }

    return LedMode::Standby;
}

RgbColor ledColorFor(LedMode mode, std::uint32_t nowMs) {
    switch (mode) {
        case LedMode::Standby:
            return {0, 0, 0};
        case LedMode::BikeWaiting:
            return ((nowMs / 400U) % 2U == 0U) ? RgbColor{0, 12, 36} : RgbColor{0, 0, 0};
        case LedMode::BikeConnected:
            return {0, 12, 36};
        case LedMode::BikeAndHr:
            return {32, 22, 0};
        case LedMode::AllConnected:
            return {0, 32, 0};
        case LedMode::AllWithApp:
            return ((nowMs / 450U) % 2U == 0U) ? RgbColor{0, 32, 0} : RgbColor{0, 0, 0};
        case LedMode::WifiOffline:
            return ((nowMs / 600U) % 2U == 0U) ? RgbColor{28, 0, 28} : RgbColor{0, 0, 0};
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
    garminSessionActive_ = false;
    neopixelWrite(static_cast<std::uint8_t>(pin_), 0, 0, 0);
}

void StatusLed::update(const smartfitness::StatusView& status,
                       const NetworkStatus& network,
                       std::uint32_t nowMs) {
    if (pin_ < 0) return;
    const bool bike = status.input.bleSelected
                          ? (status.input.link == "connected")
                          : (status.state != smartfitness::RuntimeState::Disconnected);
    updateGarminSession(bike, status.antOutput, garminSessionActive_);
    const RgbColor color = ledColorFor(evaluateLedMode(status, network, nowMs, garminSessionActive_), nowMs);
    if (initialized_ && color == last_) return;
    last_ = color;
    initialized_ = true;
    neopixelWrite(static_cast<std::uint8_t>(pin_), color.r, color.g, color.b);
}

#endif  // ARDUINO

}  // namespace web
