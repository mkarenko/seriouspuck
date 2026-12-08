# SeriousPuck UART protocol v1

UART is full duplex, 3.3 V logic, 1,000,000 baud, 8-N-1. The nRF sends input frames every 4 ms and a status frame whenever a status bit changes (and at least once per second); the RP2040 sends rumble frames as needed.

Each frame is COBS-encoded and terminated by `00`. The decoded bytes are:

| Offset | Size | Field |
|---:|---:|---|
| 0 | 1 | protocol version (`1`) |
| 1 | 1 | type: input `1`, rumble `2`, status `3` |
| 2 | 2 | sequence number, little endian |
| 4 | 2 | payload size, little endian |
| 6 | N | payload |
| 6+N | 2 | CRC-16/CCITT-FALSE, little endian, over header and payload |

All multibyte values are little endian. Unknown versions, types, lengths, or invalid CRCs are discarded and counted (`Decoder::bad_frames()`). Each direction has its own sequence counter, incremented per frame; wrap is allowed and gaps are counted as lost frames (`Decoder::lost_frames()`).

## Input (type 1, 44 bytes)

`buttons:u32`, `lx ly rx ry:i16`, `lt rt:u16`, `lpad_x lpad_y lpad_pressure rpad_x rpad_y rpad_pressure:i16`, `gyro_x gyro_y gyro_z:i16`, `accel_x accel_y accel_z:i16`, `timestamp_us:u32`.

Axes and touchpad coordinates use the signed range -32767..32767 with XInput orientation (+X right, +Y up, as OpenPuck delivers them); triggers and pressure use 0..65535. Button bits are listed in `seriouspuck::Button` ([protocol.hpp](../firmware/common/include/seriouspuck/protocol.hpp)).

`timestamp_us` is the **sender's** clock. The receiver must not compare it with its own clock. The receiver stamps each frame with its own time on arrival and neutralizes all outputs when no frame has arrived for 30 ms (`Mapper::push` / `Mapper::map`). The sender timestamp is only used for the interval between consecutive frames (gyro filtering).

## Rumble (type 2, 6 bytes)

`left:u16, right:u16, duration_ms:u16`. `duration_ms = 0` means "until the next rumble frame". Amplitudes 0..65535.

## Status (type 3, 1 byte)

A bit mask, `seriouspuck::StatusFlag`:

| Bit | Meaning |
|---:|---|
| 0 | `ControllerConnected`: a Steam Controller is paired and sending |
| 1 | `BatteryLow`: the controller reports low battery |
| 2 | `RumbleSupported`: haptics available on the connected controller |

When `ControllerConnected` clears, the nRF stops sending input frames; the RP2040 neutralizes outputs through the 30 ms timeout either way, so the status frame is informational (LED, web config).

## OpenPuck source fields

The nRF side fills the input frame from OpenPuck's `PuckInput` (`OpenPuck/triton.h` in the OpenPuck repository, one per bond slot, `g_in[slot]`): `buttons` (raw `TB_*` mask), `lx ly rx ry`, `lt rt` (0..255), `lpx lpy rpx rpy`, `ax ay az`, `gx gy gz`, `imuTimestampUs`. Notes for the encoder:

- `lt`/`rt` are 8-bit in OpenPuck; scale to `u16` (`x * 257`) for the wire.
- `PuckInput` has no touchpad pressure field; send `0` for `lpad_pressure`/`rpad_pressure`.
- `TB_*` bits differ from `seriouspuck::Button` and must be translated. `TB_VIEW` is the Start-side button and `TB_MENU` the Select-side one (named backwards in OpenPuck), so `TB_VIEW` -> `Menu` and `TB_MENU` -> `View`.
- Triggers set `TB_L2`/`TB_R2` at full pull (-> `LTClick`/`RTClick`); the mapper turns those into a full trigger value.
- `imuTimestampUs` goes straight into `timestamp_us`.
