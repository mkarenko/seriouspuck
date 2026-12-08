# Build guide

How to build the firmware from source. To put the boards together and flash them, see [assembly.md](assembly.md). Parts: [parts.md](parts.md). Wiring: [wiring.md](wiring.md).

![wiring](images/wiring-diagram.png)

## 1. Tools

- `git`, `cmake`, `arm-none-eabi-gcc`, `python3`, `node` + `npm` (GP2040-CE builds its web config)
- `arduino-cli` with the Adafruit nRF52 core (the Arduino IDE 2 ships `arduino-cli` too):

  ```sh
  arduino-cli core install adafruit:nrf52 --additional-urls https://adafruit.github.io/arduino-board-index/package_adafruit_index.json
  ```

- `adafruit-nrfutil` on `PATH` (the Adafruit core's build recipe calls it), e.g. in a venv:

  ```sh
  python3 -m venv ~/.local/share/adafruit-nrfutil-venv
  ~/.local/share/adafruit-nrfutil-venv/bin/pip install adafruit-nrfutil
  ln -s ~/.local/share/adafruit-nrfutil-venv/bin/adafruit-nrfutil ~/.local/bin/
  ```

## 2. Sources

```sh
tools/clone-upstream.sh
```

Clones GP2040-CE, OpenPuck and pico-sdk next to this repository at the commits in [`upstream.lock`](../upstream.lock), resets them to those commits and applies [`patches/`](../patches/). The upstream checkouts are build workspaces: re-running the script discards changes made in them.

## 3. Build

```sh
tools/build-firmware.sh          # everything; or: rp2040 / nrf
```

Output in `dist/`:

| File | Board |
| --- | --- |
| `seriouspuck-rp2040-xiao.uf2` | XIAO RP2040: GP2040-CE + keyboard/mouse patch + SeriousPuck UART add-on, board config `SeriousPuckXIAO` |
| `seriouspuck-nrf52840-xiao.uf2` | XIAO nRF52840: OpenPuck + UART link |
| `seriouspuck-nrf52840-xiao-uart-test.uf2` | same, sending a synthetic controller (wiring test) |
| `*-sd6.uf2` | the nRF files for a bootloader with SoftDevice S140 6.1.1 |

`ARDUINO_CLI`, `PICO_SDK_PATH` and `UPSTREAM_DIR` override the tool and checkout locations.

The first GP2040-CE build takes several minutes (it builds the web config and a protobuf generator); later builds are incremental.

### Other RP2040 boards

The RP2040-Zero prototype runs upstream GP2040-CE with the keyboard patch, board config `WaveshareZero`, configured in the web config (USB host D+ = GP0, Xbox One mode, Keyboard/Mouse Host on, Gamepad USB Host off). Authentication needs nothing more: with Xbox One mode and the USB host enabled, GP2040-CE relays the console's challenge to the original controller on the host port. A UART link on that board needs free UART pins and a board config like `SeriousPuckXIAO`.

## 4. Host tests

```sh
cmake -S . -B build && cmake --build build && ctest --test-dir build
```

Covers the wire format and the mapper. `tools/sp_uart.py selftest` checks the Python side of the protocol against itself; it was cross-checked against the C++ decoder in both directions.

## Notes

- Settings survive a firmware flash. Board-config defaults only fill settings that were never saved; to go back to them flash a config-erase `.uf2` (it overwrites the last 32 KB of flash, `0x101F8000`).
- An interrupted `.uf2` copy leaves holes in the flash; the web config then fails to load (browser error `ERR_CONTENT_DECODING_FAILED`). Copy the file again.
- The mouse is an analog stick to the game, so precise aiming is not possible.
- Seeed's wiki gives no voltage range for the 5V pad on the nRF52840 board; it is VBUS, fed with the console's 5V through the RP2040.
