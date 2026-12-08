# Patches

Patches against the upstream commits pinned in [`upstream.lock`](../upstream.lock). `tools/clone-upstream.sh` resets the upstream checkouts to those commits and applies them in file-name order.

## GP2040-CE

`gp2040-ce-keyboard-left-stick.patch` changes the Keyboard/Mouse Host add-on:

- four new keys for the **left analog stick** (default W / S / A / D), editable in the add-on page,
- the mouse is converted to a stick as a smoothed velocity instead of a one-shot deflection, with a response curve and a **Dead Zone Offset** slider (default 20%),
- full deflection at 500 / sensitivity mouse counts per millisecond (10 at the default 50%).

`gp2040-ce-seriouspuck.patch` (applies on top of the first one):

- builds the SeriousPuck UART add-on (`firmware/rp2040/gp2040ce/`) and our protocol/mapper library into GP2040-CE when `SERIOUSPUCK_ROOT` is set (CMake variable or environment), and loads it after the keyboard host,
- mouse button mapping and mouse movement mode become board-config defaults (`KEYBOARD_HOST_MOUSE_LEFT/MIDDLE/RIGHT`, `KEYBOARD_HOST_MOUSE_MOVEMENT`),
- `SeriousPuckOptions` (AddonOptions field 33) with defaults from the board config (`SERIOUSPUCK_GYRO_*`, `SERIOUSPUCK_PADDLE_*`), web config API keys `seriousPuck*` and an Add-ons -> SeriousPuck panel (gyro mode, axis, sensitivity, curve, deadzone offset, smoothing, invert, trackpads as sticks, back buttons),
- Xbox One driver: analog triggers are scaled from 0..255 to the 10-bit GIP range (upstream sends the raw byte, so a full pull read as 25%).

The board config `SeriousPuckXIAO` lives in `firmware/rp2040/gp2040ce/configs/`; `tools/build-firmware.sh` copies it into the GP2040-CE tree.

## OpenPuck

`openpuck-seriouspuck.patch` calls `spLinkBegin()` / `spLinkTask()` (`firmware/nrf/openpuck/`) from the sketch when built with `-DSERIOUSPUCK=1`, and makes the in-app updater's application base address overridable (`FWUP_APP_BASE`, 0x27000 on a XIAO nRF52840 with SoftDevice S140 7.3.0; the updater's 0x60000 image-cap check then applies only to the default 0x26000 base).

Existing GP2040-CE configs get new defaults on first boot, no reset needed. Built `.uf2` files are not stored in git (see `.gitignore`); `tools/build-firmware.sh` writes them to `dist/`.
