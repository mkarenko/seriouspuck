# Assembly and first flash (stacked XIAO boards)

Step by step from two new boards to a working adapter. Flash and test each board **before** soldering
the stack: once the nRF52840 sits on top, the RP2040's BOOT button is hard to reach.

Files to flash (built by `tools/build-firmware.sh`, see [build-guide.md](build-guide.md)):

| File | Board | What it does |
| --- | --- | --- |
| `dist/seriouspuck-rp2040-xiao.uf2` | XIAO RP2040 | GP2040-CE as an Xbox One controller, original pad as auth device, keyboard/mouse, UART receiver |
| `dist/seriouspuck-nrf52840-xiao-uart-test.uf2` | XIAO nRF52840 | OpenPuck + a **synthetic** controller on the UART: A blinks, left stick circles. For testing the wiring |
| `dist/seriouspuck-nrf52840-xiao.uf2` | XIAO nRF52840 | OpenPuck + the real Steam Controller on the UART |
| `*-sd6.uf2` | XIAO nRF52840 | the same two nRF files for a bootloader with SoftDevice S140 6.1.1 (see step 1) |

Never plug USB-C into both boards at the same time once they are stacked: the 5V pads are joined, so
two USB hosts (console and PC) would be connected to each other.

## 1. XIAO nRF52840: check the bootloader and flash the test firmware

1. Plug the nRF52840 into the PC on its own and **double-click** the tiny RST button next to the USB-C.
   A USB drive appears (`XIAO-SENSE` or similar).
2. Open `INFO_UF2.TXT` on that drive. If it says **SoftDevice S140 7.3.0** (the usual case), use the
   files without `-sd6`. If it says **S140 6.1.1**, use the `-sd6` files. The two differ only in where
   the program starts in flash; the wrong one does not start.
3. Copy `seriouspuck-nrf52840-xiao-uart-test.uf2` to the drive. It reboots by itself.
4. The **green LED** blinks: on for half a second, once per second. That is the test pattern being sent
   on the UART. (A red LED next to the USB-C may glow or flicker: that is the battery charger with no
   battery attached, it is harmless.) On the PC the board also shows up as an OpenPuck / Steam puck.

## 2. XIAO RP2040: flash GP2040-CE

1. Hold the **B** (BOOT) button, plug the RP2040 into the PC, release (or with the cable in: hold B, click R, release B). The `RPI-RP2` drive appears.
2. Copy `seriouspuck-rp2040-xiao.uf2` and wait until the drive disappears by itself (an interrupted copy
   breaks the web config; just copy again).
3. The board shows up as `GP2040-CE (Xbox One)` (`0e6f:02a4`). All settings are already baked in
   (Xbox One mode, USB host on D0/D1, UART on D6/D7, keyboard keys, mouse on the right stick), so the
   web config is not needed. Do **not** import the backup file from the RP2040-Zero: its pins differ.

## 3. Solder the stack

Wiring reference: [wiring.md](wiring.md). Both boards keep the same orientation: USB-C at the same end,
components facing up, nRF52840 on top. Pads are counted with USB-C at the top: left column D0..D6,
right column 5V, GND, 3V3, D10..D7.

1. **USB-A wires first** (the nRF will cover the top of the RP2040 later). Take four Dupont wires with
   a female end (F-F or M-F) for the adapter's pins, cut the other end off and shorten them to about
   8 cm: short wires matter for the USB data lines. Solder them to the RP2040:
   - D0 (GP26) -> adapter **D+**
   - D1 (GP27) -> adapter **D-**
   - 5V -> adapter **VCC** and GND -> adapter **GND**: solder these two to the pin stubs on the bottom
     side after step 2, or into the pads now from the bottom side.
   Check the labels on the adapter (VCC / D- / D+ / GND) rather than the pin order.
2. **Four single header pins** cut from the 1x40 strip, plastic spacer left on. Push the short end into
   the RP2040 from the top at **5V, GND, D6 and D7** (plastic on the top side) and solder them on the
   bottom. Only these four pads join the two boards. Leave 3V3 and everything else unconnected.
3. **nRF52840 on top**: slide it onto the four pins, same orientation, as high as the pins allow (pin
   tips flush with the top of the nRF). That leaves about 6-7 mm between the boards, enough for the
   USB-C plug in the RP2040. A folded piece of cardboard between the boards keeps the height while you
   solder the four pins on top of the nRF. Cut the pin tips.
4. Look at every joint with a light: no bridge between 5V and GND, no solder blob touching a
   neighbouring pad. If you have a multimeter, check that 5V to GND is not a short before powering.

## 4. Test the UART link (no Steam Controller needed)

1. Plug **only the RP2040** USB-C into the PC. Both boards power up (the nRF gets 5V through the pins)
   and the nRF's green LED blinks.
2. Open a gamepad tester (for example `jstest-gtk`, or https://hardwaretester.com/gamepad in a browser).
   **A presses once per second, the left stick turns in a circle, RT ramps up**: the link works.
3. If nothing happens, see "Debugging the UART" below.

## 5. Flash the real nRF firmware

1. Unplug the RP2040. Plug **only the nRF52840** USB-C into the PC (the RP2040 powers up too, that is
   fine), double-click its RST button and copy `seriouspuck-nrf52840-xiao.uf2` (or the `-sd6` one).
2. Unplug. From now on only the RP2040 USB-C is used (console or PC).

The green LED is now off until a paired Steam Controller is connected, then it stays on.

## 6. Console

1. Original Xbox pad (or a hub with pad + keyboard + 2.4 GHz mouse) into the USB-A socket.
2. RP2040 USB-C into the console. Log in; after that the pad can be unplugged until the console sleeps.

## 7. When the Steam Controller arrives

Pair it with OpenPuck the normal way: plug **only the nRF52840** into a PC running Steam and pair as
with the original puck (see the OpenPuck README). The pairing is stored on the nRF. Then plug the
RP2040 into the console as usual; the nRF's green LED lights up when the controller connects.

Steam Controller mapping on the Xbox: sticks, ABXY, bumpers, triggers (analog), D-pad, stick clicks,
Menu / View, Steam button = Xbox (Guide), touching a trackpad moves the stick on that side. Web config from the controller: hold **Menu + X + Y** for 4 s (with the
RP2040 plugged into a PC). **View + X + Y** for 4 s reboots the RP2040 into BOOTSEL for a firmware
update without reaching the B button.

### Gyro as a mouse, back buttons

The gyro moves the right stick (added to the physical stick), shaped like the mouse: speed -> deflection
with a curve and an offset over the game's dead zone. Settings: web config -> **Add-ons -> SeriousPuck**.

| Setting | Default | Meaning |
| --- | --- | --- |
| Gyro active | while aiming (LT) | Off / Always / while touching the right trackpad (the right pad is then not a stick) / while LT is pressed |
| Horizontal axis | Yaw | Yaw = turn the controller left/right (like a mouse); Roll = tilt it left/right |
| Sensitivity | 10 | full stick at 3600 / value deg/s (10 = 360 deg/s) |
| Curve | 70 % | 100 = linear, lower = more response to small movements |
| Deadzone offset | 20 % | skips the game's own stick dead zone, so slow turns do move the view |
| Smoothing | 70 % | 0 = rawest, higher = smoother but slower |
| Invert X / Y | off | if turning right moves the view left (or up/down is swapped) |
| Back buttons L4/L5/R4/R5 | none | any Xbox button or D-pad direction |

**Zero point:** after the controller connects, lay it still for about a second. The gyro does nothing
until then; afterwards the zero point keeps following whenever the controller rests. The gyro scale
(counts per deg/s) is assumed to be +-2000 deg/s and still needs checking with the real controller: if
the gyro is far too fast or slow at every setting, that is the place to fix
(`gyro_counts_per_dps` in `firmware/rp2040/include/seriouspuck/mapper.hpp`).

## If the RP2040 starts in the wrong mode

GP2040-CE picks the input mode from buttons held at boot and **saves** it (A = Switch, shown as
`POKKEN CONTROLLER`). The UART add-on ignores the Steam Controller for 1.5 s after start-up so this
cannot happen by accident, but an older firmware or a keyboard key held at boot can still do it. To go
back to the built-in defaults (Xbox One): BOOTSEL (hold B, click R, release B) and copy
`dist/gp2040-erase-config.uf2` (built by `tools/build-firmware.sh`; it erases the last 32 KB of flash
where GP2040-CE keeps its settings).

## Debugging the UART

You need a 3.3 V USB-UART adapter (CH340, CP2102...). Always connect its GND to GND of the stack.

- **Is the nRF sending?** Adapter RX to the nRF52840's D7 pad (TX), then
  `tools/sp_uart.py sniff /dev/ttyUSB0`. With the test firmware you see `input ... buttons=A` lines.
- **Is the RP2040 receiving?** Only on an RP2040 without the nRF on top (in the stack the nRF already
  drives that line): adapter TX to the RP2040's D7 pad (RX), then `tools/sp_uart.py send /dev/ttyUSB0`.
  The gamepad tester shows the same pattern as the test firmware. This also works today, before the
  nRF is soldered on.

Typical faults: D6 and D7 swapped (TX must meet RX: nRF D7 -> RP D7, RP D6 -> nRF D6), a missing GND,
or the wrong nRF file for the SoftDevice version (the nRF then does not start at all, no green LED).
