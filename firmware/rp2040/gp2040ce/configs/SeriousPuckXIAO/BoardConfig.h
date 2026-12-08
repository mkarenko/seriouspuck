/*
 * SPDX-License-Identifier: MIT
 * SeriousPuck: Seeed XIAO RP2040 stacked under a XIAO nRF52840 running OpenPuck.
 *
 * Pads used (USB-C at the top):
 *   D0 = GP26  USB host D+  (original Xbox pad, auth)
 *   D1 = GP27  USB host D-
 *   D2 = GP28  S2 fallback button to GND (hold while plugging in = web config)
 *   D6 = GP0   UART TX -> nRF52840 D6 (RX)
 *   D7 = GP1   UART RX <- nRF52840 D7 (TX)
 * Everything else is unused. These are only defaults: settings saved in the web config win.
 */

#ifndef PICO_BOARD_CONFIG_H_
#define PICO_BOARD_CONFIG_H_

#include "class/hid/hid.h"
#include "enums.pb.h"

#define BOARD_CONFIG_LABEL "SeriousPuck XIAO RP2040"

// Pins: no physical buttons. Only the web config fallback on D2.
#define GPIO_PIN_28 GpioAction::BUTTON_PRESS_S2

// Xbox One / Series mode; the original pad on the USB host does the authentication.
#define DEFAULT_INPUT_MODE INPUT_MODE_XBONE

// USB host (PIO) for the auth pad, a hub, keyboard and mouse. D- is D+ + 1.
#define USB_PERIPHERAL_ENABLED 1
#define USB_PERIPHERAL_PIN_DPLUS 26
#define USB_PERIPHERAL_PIN_ORDER 0
#define USB_PERIPHERAL_PIN_5V -1

// SeriousPuck UART receiver (nRF52840 -> RP2040), 1 Mbaud.
#define SERIOUSPUCK_ENABLED 1
#define SERIOUSPUCK_UART_TX_PIN 0
#define SERIOUSPUCK_UART_RX_PIN 1
// Steam Controller defaults (changeable in the web config: Add-ons -> SeriousPuck).
#define SERIOUSPUCK_GYRO_MODE 3              // 0 off, 1 always, 2 right pad touch, 3 while LT held
#define SERIOUSPUCK_GYRO_HORIZONTAL_AXIS 0   // 0 yaw (turn), 1 roll (tilt)
#define SERIOUSPUCK_GYRO_SENSITIVITY 10      // full stick at 3600/10 = 360 deg/s
#define SERIOUSPUCK_GYRO_CURVE 70            // percent, 100 = linear
#define SERIOUSPUCK_GYRO_DEADZONE 20         // percent, offset over the game's dead zone
#define SERIOUSPUCK_GYRO_SMOOTHING 70        // percent

// Keyboard and mouse on the USB host (works next to the Steam Controller).
#define KEYBOARD_HOST_ENABLED 1
#define KEYBOARD_HOST_MOUSE_MOVEMENT MOUSE_MOVEMENT_RIGHT_ANALOG
#define KEYBOARD_HOST_MOUSE_LEFT GAMEPAD_MASK_R2   // left click = RT (fire)
#define KEYBOARD_HOST_MOUSE_RIGHT GAMEPAD_MASK_L2  // right click = LT (aim)
#define KEYBOARD_HOST_MOUSE_MIDDLE 0
#define KEYBOARD_HOST_MOUSE_SENSITIVITY 50
#define KEYBOARD_HOST_MOUSE_DEADZONE 20

// Keyboard layout tested in Helldivers 2 (Xbox names in the comments).
#define KEY_DPAD_UP HID_KEY_ARROW_UP
#define KEY_DPAD_DOWN HID_KEY_ARROW_DOWN
#define KEY_DPAD_RIGHT HID_KEY_ARROW_RIGHT
#define KEY_DPAD_LEFT HID_KEY_ARROW_LEFT
#define KEY_LEFT_STICK_UP HID_KEY_W
#define KEY_LEFT_STICK_DOWN HID_KEY_S
#define KEY_LEFT_STICK_LEFT HID_KEY_A
#define KEY_LEFT_STICK_RIGHT HID_KEY_D
#define KEY_BUTTON_B1 HID_KEY_E              // A
#define KEY_BUTTON_B2 HID_KEY_C              // B
#define KEY_BUTTON_B3 HID_KEY_R              // X
#define KEY_BUTTON_B4 HID_KEY_TAB            // Y
#define KEY_BUTTON_L1 HID_KEY_CONTROL_LEFT   // LB
#define KEY_BUTTON_R1 HID_KEY_Q              // RB
#define KEY_BUTTON_L2 HID_KEY_NONE           // LT is on the right mouse button
#define KEY_BUTTON_R2 HID_KEY_NONE           // RT is on the left mouse button
#define KEY_BUTTON_S1 HID_KEY_M              // View
#define KEY_BUTTON_S2 HID_KEY_ESCAPE         // Menu
#define KEY_BUTTON_L3 HID_KEY_SHIFT_LEFT     // LS click
#define KEY_BUTTON_R3 HID_KEY_V              // RS click
#define KEY_BUTTON_A1 HID_KEY_GRAVE          // Guide
#define KEY_BUTTON_A2 HID_KEY_F2             // Share
#define KEY_BUTTON_FN -1

#endif
