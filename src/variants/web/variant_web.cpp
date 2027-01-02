// Web variant hooks: Wi-Fi + captive portal + HTTPS/HTTP web server (WebPortal)
// with the REST/WebSocket API (ApiExchange) and ANT+ USB transport.
#ifdef ARDUINO

#include <Arduino.h>

#include "ant_usb_transport.h"
#include "bridge_controller.h"
#include "config_store.h"
#include "firmware_ota.h"
#include "platform/ant_uart_serial.h"
#include "status_led.h"
#include "variant.h"
#include "web_api.h"
#include "web_portal.h"

namespace {
ApiExchange webApi;
WebPortal* webPortal = nullptr;
web::StatusLed statusLed;
#if !defined(SF_ANT_UART_TX) || !defined(SF_ANT_UART_RX)
AntUsbTransport antUsb;
#endif
}  // namespace

namespace variant {

const char* name() { return "web"; }

smartfitness::ant::AntTransport* antTransport() {
#if defined(SF_ANT_UART_TX) && defined(SF_ANT_UART_RX)
    return &antUartTransport();
#else
    // ANT+ USB stick on the DevKitC-1 "USB" (USB-OTG) port.
    return &antUsb;
#endif
}

void earlyBegin() { FirmwareOta::earlyBegin(); }

void begin(BridgeController& controller, const BridgeConfig& config) {
    static WebPortal portal(controller, webApi);
    webPortal = &portal;
    webPortal->begin(config.wifiSsid, config.wifiPassword, config.apPassword, config.httpsEnabled);
    statusLed.begin();
}

void loop(BridgeController& controller) {
    if (!webPortal) return;
    webPortal->loop();
    static std::uint32_t lastLedMs = 0;
    const std::uint32_t now = millis();
    if (static_cast<std::int32_t>(now - lastLedMs) >= 100) {
        lastLedMs = now;
        statusLed.update(controller.statusView(), webPortal->networkStatus(), now);
    }
}

}  // namespace variant

#endif  // ARDUINO
