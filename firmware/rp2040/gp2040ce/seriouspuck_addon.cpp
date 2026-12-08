#include "seriouspuck_addon.h"

#include <algorithm>

#include "drivermanager.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/uart.h"
#include "pico/time.h"
#include "seriouspuck/mapper.hpp"
#include "seriouspuck/protocol.hpp"
#include "storagemanager.h"

namespace {

// RX ring buffer filled from the UART interrupt. At 1 Mbaud the 32-byte hardware FIFO fills in
// 320 us, which the main loop cannot guarantee, so bytes are moved out in the IRQ.
constexpr uint32_t kRingSize = 1024;  // power of two
uint8_t g_ring[kRingSize];
volatile uint32_t g_head = 0;  // written by the IRQ
volatile uint32_t g_tail = 0;  // written by preprocess()
uart_inst_t* g_uart = nullptr;

// GP2040-CE picks the input mode from buttons held at boot (and saves it). Ignore the controller
// for a moment after start-up so a held button on it cannot switch the mode by accident.
constexpr uint32_t kBootIgnoreUs = 1'500'000;
uint32_t g_setup_us = 0;

seriouspuck::Decoder g_decoder;
seriouspuck::Mapper g_mapper;
uint8_t g_status = 0;

// Back button -> GP2040-CE button mask (buttons in bits 0-15, D-pad in bits 16-19).
struct Paddle {
    uint32_t steam;
    uint32_t mask;
};
Paddle g_paddles[4] = {};

// UART instance a TX pin belongs to on the RP2040: GP0/12/16/28 -> UART0, GP4/8/20/24 -> UART1.
uart_inst_t* uart_for_pin(uint pin) {
    return (((pin + 4) >> 3) & 1) ? uart1 : uart0;
}

void on_uart_rx() {
    while (uart_is_readable(g_uart)) {
        const uint8_t byte = static_cast<uint8_t>(uart_get_hw(g_uart)->dr);
        const uint32_t next = (g_head + 1) & (kRingSize - 1);
        if (next != g_tail) {
            g_ring[g_head] = byte;
            g_head = next;
        }
    }
}

uint16_t to_gp_axis(uint16_t mid, int32_t value) {
    return static_cast<uint16_t>(std::clamp<int32_t>(mid + value, 0, 0xFFFF));
}

struct ButtonPair {
    uint32_t xbox;
    uint32_t gp;
};

constexpr ButtonPair kButtons[] = {
    {seriouspuck::XboxA, GAMEPAD_MASK_B1},     {seriouspuck::XboxB, GAMEPAD_MASK_B2},
    {seriouspuck::XboxX, GAMEPAD_MASK_B3},     {seriouspuck::XboxY, GAMEPAD_MASK_B4},
    {seriouspuck::XboxLB, GAMEPAD_MASK_L1},    {seriouspuck::XboxRB, GAMEPAD_MASK_R1},
    {seriouspuck::XboxL3, GAMEPAD_MASK_L3},    {seriouspuck::XboxR3, GAMEPAD_MASK_R3},
    {seriouspuck::XboxMenu, GAMEPAD_MASK_S2},  {seriouspuck::XboxView, GAMEPAD_MASK_S1},
    {seriouspuck::XboxGuide, GAMEPAD_MASK_A1},
};

constexpr ButtonPair kDpad[] = {
    {seriouspuck::XboxDpadUp, GAMEPAD_MASK_UP},
    {seriouspuck::XboxDpadDown, GAMEPAD_MASK_DOWN},
    {seriouspuck::XboxDpadLeft, GAMEPAD_MASK_LEFT},
    {seriouspuck::XboxDpadRight, GAMEPAD_MASK_RIGHT},
};

}  // namespace

bool SeriousPuckAddon::available() {
    return SERIOUSPUCK_ENABLED && SERIOUSPUCK_UART_TX_PIN >= 0 && SERIOUSPUCK_UART_RX_PIN >= 0;
}

void SeriousPuckAddon::setup() {
    g_uart = uart_for_pin(SERIOUSPUCK_UART_TX_PIN);
    uart_init(g_uart, seriouspuck::kDefaultBaud);
    uart_set_format(g_uart, 8, 1, UART_PARITY_NONE);
    uart_set_hw_flow(g_uart, false, false);
    uart_set_fifo_enabled(g_uart, true);
    gpio_set_function(SERIOUSPUCK_UART_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(SERIOUSPUCK_UART_RX_PIN, GPIO_FUNC_UART);
    gpio_pull_up(SERIOUSPUCK_UART_RX_PIN);  // idle high while the nRF is not running

    const uint irq = (g_uart == uart0) ? UART0_IRQ : UART1_IRQ;
    irq_set_exclusive_handler(irq, on_uart_rx);
    irq_set_enabled(irq, true);
    uart_set_irq_enables(g_uart, true, false);

    // Web config: Add-ons -> SeriousPuck (defaults in config_utils.cpp / BoardConfig.h).
    const SeriousPuckOptions& options = Storage::getInstance().getAddonOptions().seriousPuckOptions;
    seriouspuck::MapperConfig config;
    config.gyro_mode = static_cast<seriouspuck::GyroMode>(std::min<uint32_t>(options.gyroMode, 3));
    config.gyro_horizontal =
        options.gyroHorizontalAxis == 1 ? seriouspuck::GyroAxis::Roll : seriouspuck::GyroAxis::Yaw;
    config.gyro_full_scale_dps = 3600.0f / std::clamp<uint32_t>(options.gyroSensitivity, 1, 100);
    config.gyro_curve = std::clamp<uint32_t>(options.gyroCurve, 20, 200) / 100.0f;
    config.gyro_deadzone_offset = std::min<uint32_t>(options.gyroDeadzone, 60) / 100.0f;
    config.gyro_smoothing = 1.0f - 0.9f * std::min<uint32_t>(options.gyroSmoothing, 100) / 100.0f;
    config.gyro_invert_x = options.gyroInvertX;
    config.gyro_invert_y = options.gyroInvertY;
    config.left_pad_stick = options.leftPadStick;
    config.right_pad_stick = options.rightPadStick;
    g_mapper.set_config(config);  // back buttons are applied below with GP2040-CE masks
    g_paddles[0] = {seriouspuck::L4, options.paddleL4};
    g_paddles[1] = {seriouspuck::L5, options.paddleL5};
    g_paddles[2] = {seriouspuck::R4, options.paddleR4};
    g_paddles[3] = {seriouspuck::R5, options.paddleR5};

    g_setup_us = time_us_32();

    // The Steam Controller has analog triggers; let the Xbox driver use the value, not only L2/R2.
    Storage::getInstance().GetGamepad()->hasAnalogTriggers = true;
}

void SeriousPuckAddon::preprocess() {
    seriouspuck::Packet packet;
    while (g_tail != g_head) {
        const uint8_t byte = g_ring[g_tail];
        g_tail = (g_tail + 1) & (kRingSize - 1);
        if (!g_decoder.push(byte, packet)) continue;
        if (packet.type == seriouspuck::MessageType::Input) {
            g_mapper.push(packet.input, time_us_32());
        } else if (packet.type == seriouspuck::MessageType::Status) {
            g_status = packet.status;
        }
    }

    const uint32_t now = time_us_32();
    if (now - g_setup_us < kBootIgnoreUs) return;
    if (!g_mapper.connected(now)) return;  // no fresh frames: leave other inputs alone
    const seriouspuck::XboxState state = g_mapper.map(now);

    Gamepad* gamepad = Storage::getInstance().GetGamepad();
    for (const auto& b : kButtons) {
        if (state.buttons & b.xbox) gamepad->state.buttons |= b.gp;
    }
    for (const auto& b : kDpad) {
        if (state.buttons & b.xbox) {
            gamepad->state.dpad |= b.gp;
            gamepad->state.dpadOriginal |= b.gp;
        }
    }

    const uint32_t raw = g_mapper.raw_buttons();
    bool paddle_lt = false, paddle_rt = false;
    for (const auto& p : g_paddles) {
        if (!(raw & p.steam) || p.mask == 0) continue;
        gamepad->state.buttons |= p.mask & 0xFFFF;
        const uint8_t dpad = (p.mask >> 16) & GAMEPAD_MASK_DPAD;
        gamepad->state.dpad |= dpad;
        gamepad->state.dpadOriginal |= dpad;
        paddle_lt |= (p.mask & GAMEPAD_MASK_L2) != 0;
        paddle_rt |= (p.mask & GAMEPAD_MASK_R2) != 0;
    }

    const uint16_t mid = DriverManager::getInstance().getDriver() != nullptr
                             ? DriverManager::getInstance().getDriver()->GetJoystickMidValue()
                             : GAMEPAD_JOYSTICK_MID;
    // Protocol axes are XInput style (+Y up); GP2040-CE uses 0 = up.
    gamepad->state.lx = to_gp_axis(mid, state.lx);
    gamepad->state.ly = to_gp_axis(mid, -static_cast<int32_t>(state.ly));
    gamepad->state.rx = to_gp_axis(mid, state.rx);
    gamepad->state.ry = to_gp_axis(mid, -static_cast<int32_t>(state.ry));
    gamepad->state.lt = paddle_lt ? 0xFF : static_cast<uint8_t>(state.lt >> 8);
    gamepad->state.rt = paddle_rt ? 0xFF : static_cast<uint8_t>(state.rt >> 8);
}
