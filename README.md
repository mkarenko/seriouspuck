# SeriousPuck

Use a wireless **Steam Controller** (or any keyboard and mouse) on an **Xbox Series X|S**.

An RP2040 running [GP2040-CE](https://github.com/OpenStickCommunity/GP2040-CE) acts as an Xbox controller towards the console. An original Xbox pad plugged into the adapter's USB host is used only for Xbox authentication. For the Steam Controller, a second board (nRF52840 running [OpenPuck](https://github.com/safijari/openpuck)) receives the controller over its 2.4 GHz radio and hands the input to the RP2040 over UART.

![SeriousPuck boards](docs/images/boards-visual.png)

## Status

| Part | State |
| --- | --- |
| RP2040 + GP2040-CE as Xbox One controller, auth through an original Xbox pad on the USB host | **works** (tested on an Xbox Series console) |
| Keyboard and mouse through a USB hub on the same host port | **works**: keyboard keys as buttons, **WASD as the left stick** and the **mouse as the right stick** (patch in [`patches/`](patches/)); mouse feel is only so-so because it is an analog stick |
| OpenPuck on a XIAO nRF52840 + UART output to the RP2040 | **builds** (`dist/seriouspuck-nrf52840-xiao*.uf2`), not tested on hardware yet |
| GP2040-CE UART receiver add-on + XIAO RP2040 board config | **builds** (`dist/seriouspuck-rp2040-xiao.uf2`), not tested on hardware yet |
| Steam Controller mapping: sticks, buttons, analog triggers, D-pad, Steam = Xbox button, trackpad touch = stick | written, waits for a controller |
| Gyro as mouse (right stick), back buttons | yes, set in the web config (Add-ons -> SeriousPuck); gyro scale still to verify on hardware |
| Rumble back to the controller | not yet |

The console does not need the pad after login: once you are logged in the pad can be unplugged and input keeps working until the console sleeps or turns off.

## Repository layout

| Path | What it is |
| --- | --- |
| [`docs/assembly.md`](docs/assembly.md) | soldering the stack, flashing and testing, step by step |
| [`docs/build-guide.md`](docs/build-guide.md) | building the firmware from source |
| [`docs/parts.md`](docs/parts.md) | parts list |
| [`docs/wiring.md`](docs/wiring.md) | pin-to-pin wiring |
| [`docs/protocol.md`](docs/protocol.md) | UART protocol between the two boards |
| [`docs/history/architecture-pl.md`](docs/history/architecture-pl.md) | original 2025 design brief (Polish, historical) |
| [`docs/images/`](docs/images/) | wiring diagram and illustrations |
| [`firmware/`](firmware/) | protocol library and input mapper (host-buildable), the GP2040-CE add-on and board config, the OpenPuck UART link |
| [`tests/`](tests/) | host unit tests for the protocol and the mapper (`ctest`) |
| [`upstream.lock`](upstream.lock) | pinned commits of GP2040-CE, OpenPuck and pico-sdk |
| [`patches/`](patches/) | patches for GP2040-CE (keyboard left stick, mouse, SeriousPuck add-on hook) and OpenPuck (UART link hook) |
| [`tools/`](tools/) | `clone-upstream.sh` (fetch pinned upstreams, apply patches), `build-firmware.sh` (build all `.uf2` into `dist/`), `sp_uart.py` (UART sniffer/sender for a USB-UART adapter), wiring diagram generator |

## Upstream sources

This repository contains only SeriousPuck's own files. The upstream projects are separate checkouts next to it, not part of this repository. The exact commits are pinned in [`upstream.lock`](upstream.lock) (GP2040-CE v0.7.12-117, which includes the Xbox auth relay from PR #1684, OpenPuck 0.9.68, pico-sdk 2.3.1). Two commands fetch them, apply the patches and build every `.uf2`:

```sh
tools/clone-upstream.sh
tools/build-firmware.sh
```

Details: [`docs/build-guide.md`](docs/build-guide.md). Putting the boards together: [`docs/assembly.md`](docs/assembly.md).

## Build and test the portable core

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

The tests cover the wire format (COBS, CRC, rejection of corrupt frames, lost-frame counting) and the mapper (stale timeout on the receiver's clock, button translation, paddles, touchpads, gyro). CI runs them on every push.


## License

MIT, see [`LICENSE`](LICENSE). GP2040-CE and OpenPuck keep their own licenses.
