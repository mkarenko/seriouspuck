# nRF52840 (OpenPuck) side

`openpuck/seriouspuck_link.cpp` is added to the OpenPuck sketch by `tools/build-firmware.sh` (with `../common/src/protocol.cpp`). Every 4 ms it takes the first linked bond slot's decoded input (`g_in`), translates the OpenPuck `TB_*` buttons to `seriouspuck::Button` and sends an `Input` frame; a `Status` frame goes out on change and once per second. A synthetic controller replaces `g_in` when built with `-DSERIOUSPUCK_UART_TEST=1`.

Board: Seeed XIAO nRF52840. UART on UARTE1, driven directly (the pins are not in the Feather pin map the build uses): **D7 (P1.12) = TX, D6 (P1.11) = RX**, straight through to the RP2040's D7 (GP1, RX) and D6 (GP0, TX). The green LED (P0.30) is on while a controller is linked (test build: blinks).

The build uses the Adafruit Feather nRF52840 profile with `openpuck/nrf52840_s140_v7.ld`: the XIAO's bootloader carries SoftDevice S140 7.3.0, so the application starts at 0x27000 instead of 0x26000. OpenPuck never enables the SoftDevice, so nothing else changes. The `-sd6` builds keep 0x26000 for a bootloader with S140 6.1.1.

Not done yet: receiving `Rumble` frames and forwarding them to OpenPuck's haptics.
