#!/usr/bin/env bash
# Builds the SeriousPuck firmware for the stacked Seeed XIAO boards into dist/:
#
#   seriouspuck-rp2040-xiao.uf2               XIAO RP2040: GP2040-CE + patches + SeriousPuck UART add-on
#   seriouspuck-nrf52840-xiao.uf2             XIAO nRF52840: OpenPuck + UART link to the RP2040
#   seriouspuck-nrf52840-xiao-uart-test.uf2   same, but sends a synthetic controller (wiring test,
#                                             no Steam Controller needed)
#   *-sd6.uf2                                 the two nRF files for a bootloader with SoftDevice
#                                             S140 6.1.1 (INFO_UF2.TXT on the XIAO drive tells which)
#
# Usage: tools/build-firmware.sh [all|rp2040|nrf]
#
# Run tools/clone-upstream.sh first (GP2040-CE, OpenPuck and pico-sdk next to this repository).
# Needs cmake, arm-none-eabi-gcc, node/npm (GP2040-CE web config), python3, arduino-cli with the
# adafruit:nrf52 core and adafruit-nrfutil on PATH. See docs/build-guide.md.
set -euo pipefail

here=$(cd "$(dirname "$0")/.." && pwd)
up=${UPSTREAM_DIR:-"$(cd "$here/.." && pwd)"}
dist="$here/dist"
what=${1:-all}
mkdir -p "$dist"

ARDUINO_CLI=${ARDUINO_CLI:-$(command -v arduino-cli ||
    echo /opt/arduino-ide/resources/app/lib/backend/resources/arduino-cli)}

build_rp2040() {
    local gp="$up/GP2040-CE"
    echo "== GP2040-CE for XIAO RP2040"
    rm -rf "$gp/configs/SeriousPuckXIAO"
    cp -r "$here/firmware/rp2040/gp2040ce/configs/SeriousPuckXIAO" "$gp/configs/"
    export PICO_SDK_PATH=${PICO_SDK_PATH:-"$up/pico-sdk"}
    GP2040_BOARDCONFIG=SeriousPuckXIAO cmake -S "$gp" -B "$gp/build-seriouspuck" \
        -DCMAKE_BUILD_TYPE=Release -DSERIOUSPUCK_ROOT="$here" \
        -DNPM_EXECUTABLE="$(command -v npm)" -DNODEJS_EXECUTABLE="$(command -v node)" >/dev/null
    GP2040_BOARDCONFIG=SeriousPuckXIAO cmake --build "$gp/build-seriouspuck" --parallel
    cp "$gp"/build-seriouspuck/GP2040-CE_*_SeriousPuckXIAO.uf2 "$dist/seriouspuck-rp2040-xiao.uf2"
    echo "-> dist/seriouspuck-rp2040-xiao.uf2"

    # Erases the GP2040-CE settings (last 32 KB of the 2 MB flash) so the board-config defaults apply.
    python3 - "$dist/gp2040-erase-config.uf2" <<'PY'
import struct, sys
base, n = 0x101F8000, 0x8000 // 256
with open(sys.argv[1], "wb") as f:
    for i in range(n):
        f.write(struct.pack("<8I", 0x0A324655, 0x9E5D5157, 0x2000, base + i * 256, 256, i, n, 0xE48BFF56)
                + b"\xff" * 256 + b"\x00" * 220 + struct.pack("<I", 0x0AB16F30))
PY
    echo "-> dist/gp2040-erase-config.uf2"
}

# Prints a variable of the Makefile in directory $1 (with OpenPuck's defaults applied).
make_var() {
    printf 'print-%s: ; @echo $(%s)\n' "$2" "$2" |
        make -s --no-print-directory -C "$1" -f Makefile -f - "print-$2"
}

build_nrf() {
    local op="$up/OpenPuck" sk="$up/OpenPuck/OpenPuck"
    local core uf2conv
    core="$("$ARDUINO_CLI" config get directories.data)/packages/adafruit/hardware/nrf52"
    uf2conv=$(find "$core" -name uf2conv.py 2>/dev/null | sort | tail -n1)
    [ -n "$uf2conv" ] || { echo "uf2conv.py not found: install the adafruit:nrf52 core" >&2; exit 1; }

    # Our sources go into the sketch folder; the protocol header comes in via -I.
    cp "$here/firmware/nrf/openpuck/seriouspuck_link.h" "$here/firmware/nrf/openpuck/seriouspuck_link.cpp" "$sk/"
    cp "$here/firmware/common/src/protocol.cpp" "$sk/seriouspuck_protocol.cpp"

    # XIAO nRF52840 ships with SoftDevice S140 7.3.0, so the app starts at 0x27000 (Feather / S140
    # 6.1.1: 0x26000). OpenPuck never enables the SoftDevice, so only the start address differs:
    # build for the Feather pin map with a linker script moved up by 4 KB. The -sd6 files keep the
    # Feather layout for a bootloader that carries S140 6.1.1.
    # The USB/TinyUSB defines and the linker flags change between OpenPuck versions: take them from
    # OpenPuck's own Makefile instead of copying them here.
    local usb_flags link_flags common
    usb_flags=$(make_var "$op" USB_EXTRA_FLAGS)
    link_flags=$(make_var "$op" OPENPUCK_LINK_FLAGS)
    common="$usb_flags -DSERIOUSPUCK=1 -I$here/firmware/common/include"
    local core_ld
    core_ld=$(find "$core" -path '*cores/nRF5/linker/nrf52840_s140_v6.ld' | sort | tail -n1)

    local sd variant flags ldscript name
    for sd in 7 6; do
        for variant in normal uart-test; do
            flags="$common"
            name="seriouspuck-nrf52840-xiao"
            if [ "$sd" = 7 ]; then
                flags+=" -DFWUP_APP_BASE=0x27000UL"
                ldscript="$here/firmware/nrf/openpuck/nrf52840_s140_v7.ld"
            else
                ldscript="$core_ld"
            fi
            if [ "$variant" = uart-test ]; then
                flags+=" -DSERIOUSPUCK_UART_TEST=1"
                name+="-uart-test"
            fi
            [ "$sd" = 6 ] && name+="-sd6"
            echo "== OpenPuck for XIAO nRF52840 ($variant, S140 $sd)"
            "$ARDUINO_CLI" compile -b adafruit:nrf52:feather52840 --clean \
                --build-path "$op/build-seriouspuck" --output-dir "$op/build-seriouspuck/out" \
                --build-property "build.extra_flags=$flags" \
                --build-property "compiler.cpp.extra_flags=-std=gnu++17" \
                --build-property "compiler.c.elf.extra_flags=$link_flags" \
                --build-property "build.ldscript=$ldscript" \
                "$sk" | tail -n 2
            python3 "$uf2conv" -f 0xADA52840 -c -o "$dist/$name.uf2" \
                "$op/build-seriouspuck/out/OpenPuck.ino.hex" >/dev/null
            echo "-> dist/$name.uf2"
        done
    done
}

case "$what" in
    all) build_rp2040; build_nrf ;;
    rp2040) build_rp2040 ;;
    nrf) build_nrf ;;
    *) echo "usage: $0 [all|rp2040|nrf]" >&2; exit 2 ;;
esac
