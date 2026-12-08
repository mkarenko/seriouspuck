# RP2040 (GP2040-CE) side

`gp2040ce/seriouspuck_addon.cpp` is a GP2040-CE add-on, compiled into GP2040-CE by `patches/gp2040-ce-seriouspuck.patch`. It reads the UART in an interrupt into a ring buffer, decodes frames with `seriouspuck::Decoder`, feeds `Input` frames to `Mapper::push(input, time_us_32())` and, while the link is fresh (30 ms), writes `Mapper::map()` into the gamepad state: buttons and D-pad are OR-ed with other inputs, sticks and triggers are replaced. Protocol axes are XInput style (+Y up) and are converted to GP2040-CE's 0 = up.

`gp2040ce/configs/SeriousPuckXIAO/BoardConfig.h`: Seeed XIAO RP2040 defaults. UART **D6 (GP0) = TX, D7 (GP1) = RX** to the nRF52840's D6 / D7 (straight through), USB host on D0 (GP26, D+) and D1 (GP27, D-), web config fallback button on D2 (GP28), Xbox One mode, keyboard/mouse host on with the tested key layout. Authentication is done by GP2040-CE's Xbox One driver with the original controller on the PIO USB host.

Not done yet: forwarding Xbox rumble to the nRF, exposing `Decoder::bad_frames()` / `lost_frames()` in the web config. Gyro, trackpad and back-button settings are in the web config (Add-ons -> SeriousPuck, `SeriousPuckOptions` added to `config.proto` by the patch).
