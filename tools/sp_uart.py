#!/usr/bin/env python3
"""SeriousPuck UART helper for a USB-UART adapter (CH340, CP2102, FTDI...) at 3.3 V.

  sniff PORT   read frames from the nRF52840 (adapter RX on nRF D7/TX, GND to GND) and print them
  send  PORT   send a synthetic controller to the RP2040 (adapter TX on RP2040 D7/RX, GND to GND):
               A blinking, left stick circling, the same pattern as the nRF uart-test firmware

Protocol: docs/protocol.md (COBS frames, CRC-16/CCITT-FALSE, 1 Mbaud 8N1). Needs pyserial.
"""
import argparse
import math
import struct
import sys
import time

BAUD = 1_000_000
VERSION = 1
INPUT, RUMBLE, STATUS = 1, 2, 3
INPUT_FMT = "<I4h2H12hI"  # buttons, lx ly rx ry, lt rt, 6 pad, 3 gyro, 3 accel, timestamp
BUTTONS = ["A", "B", "X", "Y", "LB", "RB", "L3", "R3", "Menu", "View", "Up", "Down", "Left",
           "Right", "L4", "L5", "R4", "R5", "LPadClick", "RPadClick", "LPadTouch", "RPadTouch",
           "LTClick", "RTClick", "LGrip", "RGrip", "Guide"]


def crc16(data: bytes) -> int:
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def cobs_encode(data: bytes) -> bytes:
    out, block = bytearray(), bytearray()
    for b in data:
        if b == 0:
            out += bytes([len(block) + 1]) + block
            block.clear()
        else:
            block.append(b)
            if len(block) == 254:
                out += bytes([255]) + block
                block.clear()
    out += bytes([len(block) + 1]) + block
    return bytes(out)


def cobs_decode(data: bytes) -> bytes:
    out, i = bytearray(), 0
    while i < len(data):
        code = data[i]
        if code == 0 or i + code > len(data) + 1:
            raise ValueError("bad COBS")
        out += data[i + 1:i + code]
        i += code
        if code < 255 and i < len(data):
            out.append(0)
    return bytes(out)


def frame(msg_type: int, seq: int, payload: bytes) -> bytes:
    raw = struct.pack("<BBHH", VERSION, msg_type, seq & 0xFFFF, len(payload)) + payload
    raw += struct.pack("<H", crc16(raw))
    return cobs_encode(raw) + b"\x00"


def parse(raw: bytes):
    if len(raw) < 8 or crc16(raw[:-2]) != struct.unpack("<H", raw[-2:])[0]:
        return None
    version, msg_type, seq, size = struct.unpack("<BBHH", raw[:6])
    payload = raw[6:-2]
    if version != VERSION or size != len(payload):
        return None
    return msg_type, seq, payload


def sniff(port):
    import serial
    s = serial.Serial(port, BAUD, timeout=0.1)
    buf, frames, bad, last = bytearray(), 0, 0, time.monotonic()
    while True:
        buf += s.read(4096)
        while b"\x00" in buf:
            chunk, _, rest = bytes(buf).partition(b"\x00")
            buf = bytearray(rest)
            try:
                p = parse(cobs_decode(chunk))
            except ValueError:
                p = None
            if p is None:
                bad += 1
                continue
            frames += 1
            msg_type, seq, payload = p
            if msg_type == STATUS:
                print(f"status seq={seq} flags=0x{payload[0]:02x}")
            elif msg_type == INPUT and time.monotonic() - last > 0.2:
                last = time.monotonic()
                v = struct.unpack(INPUT_FMT, payload)
                names = [n for i, n in enumerate(BUTTONS) if v[0] >> i & 1]
                print(f"input seq={seq} buttons={'+'.join(names) or '-'} L=({v[1]},{v[2]}) "
                      f"R=({v[3]},{v[4]}) LT={v[5]} RT={v[6]} frames={frames} bad={bad}")


def send(port):
    import serial
    s = serial.Serial(port, BAUD)
    seq, t0 = 0, time.monotonic()
    while True:
        ms = int((time.monotonic() - t0) * 1000)
        phase = (ms % 2000) / 2000 * 2 * math.pi
        if ms % 1000 < 4:
            s.write(frame(STATUS, seq, bytes([1])))
        else:
            fields = [1 if ms % 1000 < 500 else 0, int(20000 * math.cos(phase)),
                      int(20000 * math.sin(phase)), 0, 0, 0, (ms % 2000) * 32] + [0] * 12
            fields.append(ms * 1000 & 0xFFFFFFFF)
            s.write(frame(INPUT, seq, struct.pack(INPUT_FMT, *fields)))
        seq += 1
        time.sleep(0.004)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawTextHelpFormatter)
    ap.add_argument("command", choices=["sniff", "send", "selftest"])
    ap.add_argument("port", nargs="?")
    a = ap.parse_args()
    if a.command == "selftest":
        f = frame(INPUT, 7, struct.pack(INPUT_FMT, *([5, 1, -1, 2, -2, 3, 4] + [0] * 12 + [99])))
        assert parse(cobs_decode(f[:-1])) is not None
        sys.stdout.buffer.write(f)
        return
    if not a.port:
        ap.error("port required, e.g. /dev/ttyUSB0")
    (sniff if a.command == "sniff" else send)(a.port)


if __name__ == "__main__":
    main()
