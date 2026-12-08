#pragma once

// GP2040-CE add-on: receives SeriousPuck UART frames from the nRF52840 (OpenPuck) and feeds the
// decoded Steam Controller state into the gamepad state. Pins come from the board config
// (BoardConfig.h); gyro, trackpad and back-button options from the web config (Add-ons ->
// SeriousPuck, SeriousPuckOptions in config.proto).

#include <cstdint>
#include <string>

#include "gpaddon.h"

#ifndef SERIOUSPUCK_ENABLED
#define SERIOUSPUCK_ENABLED 0
#endif

// RP2040 UART pins. Defaults match the XIAO RP2040 stack: D6 = GP0 (TX), D7 = GP1 (RX).
#ifndef SERIOUSPUCK_UART_TX_PIN
#define SERIOUSPUCK_UART_TX_PIN 0
#endif
#ifndef SERIOUSPUCK_UART_RX_PIN
#define SERIOUSPUCK_UART_RX_PIN 1
#endif

#define SeriousPuckName "SeriousPuck"

class SeriousPuckAddon : public GPAddon {
   public:
    bool available() override;
    void setup() override;
    void preprocess() override;
    void process() override {}
    void postprocess(bool) override {}
    void reinit() override {}
    std::string name() override { return SeriousPuckName; }
};
