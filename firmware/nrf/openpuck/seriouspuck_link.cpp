// seriouspuck_link.cpp -- SeriousPuck UART output for OpenPuck.
//
// Every 4 ms the first linked bond slot's g_in is translated to a seriouspuck::Input frame and
// sent on UARTE1 at 1 Mbaud (protocol: docs/protocol.md in the seriouspuck repository). A Status
// frame goes out when the link state changes and at least once per second.
//
// UARTE1 is driven directly (no Arduino Uart/Serial1): the pins are fixed nRF GPIOs of the XIAO
// nRF52840 and are not in the Feather variant's pin map this build uses.
//
// Build with -DSERIOUSPUCK_UART_TEST=1 to send a synthetic controller (A blinking, left stick
// circling) instead of g_in, for testing the wiring before a Steam Controller is paired.
#include "seriouspuck_link.h"

#include <Arduino.h>
#include <math.h>
#include <nrf.h>
#include <nrf_gpio.h>

#include "bonds.h"
#include "seriouspuck/protocol.hpp"
#include "triton.h"

#ifndef SERIOUSPUCK_UART_TEST
#define SERIOUSPUCK_UART_TEST 0
#endif

// XIAO nRF52840: D7 = P1.12 (TX), D6 = P1.11 (RX). Straight through to the RP2040's D7 (RX) / D6
// (TX).
#ifndef SP_UART_TX_PIN
#define SP_UART_TX_PIN NRF_GPIO_PIN_MAP(1, 12)
#endif
#ifndef SP_UART_RX_PIN
#define SP_UART_RX_PIN NRF_GPIO_PIN_MAP(1, 11)
#endif
// XIAO nRF52840 green LED (active low): on while frames go out for a linked controller.
#ifndef SP_LED_PIN
#define SP_LED_PIN NRF_GPIO_PIN_MAP(0, 30)
#endif

static constexpr uint32_t kInputPeriodUs = 4000;
static constexpr uint32_t kStatusPeriodMs = 1000;
static constexpr unsigned long kLinkTimeoutMs = 300;  // same as anySlotLinkUp()

static uint8_t s_tx[seriouspuck::kMaxEncodedFrame];
static bool s_txBusy = false;
static uint16_t s_seq = 0;
static uint32_t s_lastInputUs = 0;
static unsigned long s_lastStatusMs = 0;
static uint8_t s_lastStatus = 0xFF;

static void uartBegin() {
    NRF_UARTE1->ENABLE = UARTE_ENABLE_ENABLE_Disabled;
    nrf_gpio_pin_set(SP_UART_TX_PIN);
    nrf_gpio_cfg_output(SP_UART_TX_PIN);
    nrf_gpio_cfg_input(SP_UART_RX_PIN, NRF_GPIO_PIN_PULLUP);
    NRF_UARTE1->PSEL.TXD = SP_UART_TX_PIN;
    NRF_UARTE1->PSEL.RXD = SP_UART_RX_PIN;
    NRF_UARTE1->PSEL.RTS = 0xFFFFFFFFu;
    NRF_UARTE1->PSEL.CTS = 0xFFFFFFFFu;
    NRF_UARTE1->BAUDRATE = UARTE_BAUDRATE_BAUDRATE_Baud1M;
    NRF_UARTE1->CONFIG = 0;  // 8N1, no flow control
    NRF_UARTE1->INTENCLR = 0xFFFFFFFFu;
    NRF_UARTE1->EVENTS_ENDTX = 0;
    NRF_UARTE1->ENABLE = UARTE_ENABLE_ENABLE_Enabled;
}

static bool txIdle() {
    if (!s_txBusy) return true;
    if (NRF_UARTE1->EVENTS_ENDTX) {
        NRF_UARTE1->EVENTS_ENDTX = 0;
        s_txBusy = false;
        return true;
    }
    return false;
}

// Non-blocking: a frame takes ~0.6 ms at 1 Mbaud, far less than the 4 ms period. If the previous
// one is still going out the new frame is dropped rather than stalling the RF loop.
static void sendPacket(seriouspuck::Packet& p) {
    if (!txIdle()) return;
    p.sequence = s_seq;
    const size_t n = seriouspuck::encode(p, s_tx, sizeof(s_tx));
    if (n == 0) return;
    s_seq++;
    NRF_UARTE1->TXD.PTR = (uint32_t)s_tx;
    NRF_UARTE1->TXD.MAXCNT = n;
    NRF_UARTE1->EVENTS_ENDTX = 0;
    NRF_UARTE1->TASKS_STARTTX = 1;
    s_txBusy = true;
}

static uint32_t translateButtons(uint32_t tb) {
    struct Pair {
        uint32_t tb;
        uint32_t sp;
    };
    static const Pair kMap[] = {
        {TB_A, seriouspuck::A},
        {TB_B, seriouspuck::B},
        {TB_X, seriouspuck::X},
        {TB_Y, seriouspuck::Y},
        {TB_LB, seriouspuck::LB},
        {TB_RB, seriouspuck::RB},
        {TB_L3, seriouspuck::L3},
        {TB_R3, seriouspuck::R3},
        {TB_VIEW, seriouspuck::Menu},  // TB_VIEW is the Start-side button (see triton.h)
        {TB_MENU, seriouspuck::View},
        {TB_DUP, seriouspuck::DpadUp},
        {TB_DDN, seriouspuck::DpadDown},
        {TB_DLF, seriouspuck::DpadLeft},
        {TB_DRT, seriouspuck::DpadRight},
        {TB_L4, seriouspuck::L4},
        {TB_L5, seriouspuck::L5},
        {TB_R4, seriouspuck::R4},
        {TB_R5, seriouspuck::R5},
        {TB_LPADC, seriouspuck::LPadClick},
        {TB_RPADC, seriouspuck::RPadClick},
        {TB_LPADT, seriouspuck::LPadTouch},
        {TB_RPADT, seriouspuck::RPadTouch},
        {TB_L2, seriouspuck::LTClick},
        {TB_R2, seriouspuck::RTClick},
        {TB_STEAM, seriouspuck::Guide},
    };
    uint32_t out = 0;
    for (const Pair& p : kMap)
        if (tb & p.tb) out |= p.sp;
    return out;
}

static void fillFromPuck(const PuckInput& in, seriouspuck::Input& out) {
    out.buttons = translateButtons(in.buttons);
    out.lx = in.lx;
    out.ly = in.ly;
    out.rx = in.rx;
    out.ry = in.ry;
    out.lt = (uint16_t)(in.lt * 257u);
    out.rt = (uint16_t)(in.rt * 257u);
    out.lpad_x = in.lpx;
    out.lpad_y = in.lpy;
    out.lpad_pressure = 0;  // PuckInput has no pad pressure
    out.rpad_x = in.rpx;
    out.rpad_y = in.rpy;
    out.rpad_pressure = 0;
    out.gyro_x = in.gx;
    out.gyro_y = in.gy;
    out.gyro_z = in.gz;
    out.accel_x = in.ax;
    out.accel_y = in.ay;
    out.accel_z = in.az;
    out.timestamp_us = in.imuTimestampUs;
}

#if SERIOUSPUCK_UART_TEST
// Synthetic controller: A on for 0.5 s every second, left stick circling once per 2 s, right
// trigger ramping. Lets the RP2040 side be tested with a plain gamepad tester.
static void fillTest(seriouspuck::Input& out, uint32_t nowUs) {
    const uint32_t ms = nowUs / 1000;
    const float phase = (float)(ms % 2000) / 2000.0f * 6.2831853f;
    out.buttons = ((ms % 1000) < 500) ? seriouspuck::A : 0;
    out.lx = (int16_t)(20000.0f * cosf(phase));
    out.ly = (int16_t)(20000.0f * sinf(phase));
    out.rt = (uint16_t)((ms % 2000) * 32);
    out.timestamp_us = nowUs;
}
#endif

// First bond slot whose controller answered within the link timeout, or -1.
static int linkedSlot() {
    for (int s = 0; s < NSLOT; s++)
        if (g_slot[s].used && millis() - g_connReplyMs[s] < kLinkTimeoutMs) return s;
    return -1;
}

void spLinkBegin() {
    uartBegin();
    nrf_gpio_pin_set(SP_LED_PIN);  // off (active low)
    nrf_gpio_cfg_output(SP_LED_PIN);
}

void spLinkTask() {
    const uint32_t nowUs = micros();
    if ((uint32_t)(nowUs - s_lastInputUs) < kInputPeriodUs) return;
    s_lastInputUs = nowUs;

    seriouspuck::Packet p;
#if SERIOUSPUCK_UART_TEST
    const bool linked = true;
    p.type = seriouspuck::MessageType::Input;
    fillTest(p.input, nowUs);
#else
    const int slot = linkedSlot();
    const bool linked = slot >= 0;
    if (linked) {
        p.type = seriouspuck::MessageType::Input;
        fillFromPuck(g_in[slot], p.input);
    }
#endif
    // LED: steady while a controller is linked (test build: blinks with the synthetic A button)
#if SERIOUSPUCK_UART_TEST
    if (p.input.buttons & seriouspuck::A)
        nrf_gpio_pin_clear(SP_LED_PIN);
    else
        nrf_gpio_pin_set(SP_LED_PIN);
#else
    if (linked)
        nrf_gpio_pin_clear(SP_LED_PIN);
    else
        nrf_gpio_pin_set(SP_LED_PIN);
#endif

    // One frame per tick. A due status frame takes the slot of one input frame (at most once per
    // second, the RP2040 holds the last input for 30 ms so nothing is noticeable).
    const uint8_t status = linked ? seriouspuck::ControllerConnected : 0;
    const unsigned long nowMs = millis();
    if (status != s_lastStatus || nowMs - s_lastStatusMs >= kStatusPeriodMs) {
        if (txIdle()) {
            seriouspuck::Packet st;
            st.type = seriouspuck::MessageType::Status;
            st.status = status;
            sendPacket(st);
            s_lastStatus = status;
            s_lastStatusMs = nowMs;
        }
        return;
    }
    if (linked) sendPacket(p);
}
