#!/usr/bin/env python3
"""Generates docs/images/soldering-pl.svg: what to solder where (Polish labels), for the stacked XIAO boards.

Usage: python3 tools/make_soldering_guide.py
       rsvg-convert -w 2400 docs/images/soldering-pl.svg -o docs/images/soldering-pl.png
"""
from pathlib import Path

W, H = 1600, 1180
K = 13.0                      # px per mm
BW, BH = 17.8 * K, 21.0 * K   # XIAO board
PITCH = 2.54 * K
FIRST = 4.9 * K

GREEN, RED, BLACK, PURPLE, TEAL, GREY = "#16a34a", "#dc2626", "#222222", "#7c3aed", "#0891b2", "#6b7280"
LEFT = ["D0", "D1", "D2", "D3", "D4", "D5", "D6"]
RIGHT = ["5V", "GND", "3V3", "D10", "D9", "D8", "D7"]

out = []


def add(s):
    out.append(s)


def text(x, y, s, size=18, anchor="middle", color="#1f2937", weight="normal"):
    add(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" text-anchor="{anchor}" fill="{color}" '
        f'font-weight="{weight}">{s}</text>')


def line(pts, color, w=5, dash=None):
    d = " ".join(f"{x:.1f},{y:.1f}" for x, y in pts)
    ex = f' stroke-dasharray="{dash}"' if dash else ""
    add(f'<polyline points="{d}" fill="none" stroke="{color}" stroke-width="{w}" '
        f'stroke-linecap="round" stroke-linejoin="round"{ex}/>')


def badge(x, y, n, color):
    add(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="15" fill="{color}" stroke="#fff" stroke-width="3"/>')
    text(x, y + 6, str(n), 17, "middle", "#fff", "bold")


def board(x0, y0, title, sub, color, marks):
    """marks: {pad name: (fill colour, number or None)}; returns {pad name: (x, y)}"""
    add(f'<rect x="{x0}" y="{y0}" width="{BW:.1f}" height="{BH:.1f}" rx="18" fill="#1f2937" '
        f'stroke="{color}" stroke-width="5"/>')
    add(f'<rect x="{x0 + BW / 2 - 42:.1f}" y="{y0 - 18}" width="84" height="44" rx="8" fill="#cbd5e1" '
        f'stroke="#64748b" stroke-width="2"/>')
    text(x0 + BW / 2, y0 + 8, "USB-C", 14, "middle", "#334155", "bold")
    add(f'<rect x="{x0 + BW / 2 - 34:.1f}" y="{y0 + 110:.1f}" width="68" height="68" rx="6" fill="#e5e7eb"/>')
    pos = {}
    for i in range(7):
        y = y0 + FIRST + i * PITCH
        for side, name in (("L", LEFT[i]), ("R", RIGHT[i])):
            x = x0 + 10 if side == "L" else x0 + BW - 10
            fill, num = marks.get(name, ("#9ca3af", None))
            used = name in marks
            add(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{12 if used else 10}" fill="{fill}" '
                f'stroke="{"#fff" if used else "#d1d5db"}" stroke-width="{3 if used else 1.5}"/>')
            tx = x + 22 if side == "L" else x - 22
            text(tx, y + 6, name, 16 if used else 14, "start" if side == "L" else "end",
                 "#ffffff" if used else "#9ca3af", "bold" if used else "normal")
            pos[name] = (x, y)
            if num is not None:
                bx = x - 44 if side == "L" else x + 44
                badge(bx, y, num, fill)
    return pos


add(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" '
    f'font-family="DejaVu Sans, Arial, sans-serif">')
add(f'<rect width="{W}" height="{H}" fill="#f8fafc"/>')
text(W / 2, 52, "SeriousPuck - co gdzie lutować", 36, "middle", "#0f172a", "bold")
text(W / 2, 86, "Widok z góry, USB-C u góry, elementami do góry. Obie płytki XIAO mają ten sam układ padów.",
     18, "middle", "#475569")

# ---------------------------------------------------------------- the two boards
stack = {"5V": (RED, 1), "GND": (BLACK, 2), "D6": (TEAL, 3), "D7": (PURPLE, 4)}
rp_marks = {k: (c, None) for k, (c, _) in stack.items()}
rp_marks.update({"D0": (GREEN, None), "D1": ("#f59e0b", None)})
RX0, RY0 = 140, 200
NX0, NY0 = 700, 200
rp = board(RX0, RY0, "XIAO RP2040", "dolna płytka", "#dc2626", rp_marks)
nrf = board(NX0, NY0, "XIAO nRF52840", "górna płytka", "#16a34a", stack)
text(RX0 + BW / 2, RY0 - 40, "XIAO RP2040 (na dole)", 22, "middle", "#b91c1c", "bold")
text(NX0 + BW / 2, NY0 - 40, "XIAO nRF52840 (na górze)", 22, "middle", "#15803d", "bold")

# pin legend between the boards
lx = (RX0 + BW + NX0) / 2 + 40
text(lx, 236, "4 piny między płytkami", 19, "middle", "#0f172a", "bold")
text(lx, 260, "każdy łączy TEN SAM pad", 15, "middle", "#475569")
text(lx, 280, "na obu płytkach (ten sam kolor)", 15, "middle", "#475569")
for i, (name, (col, num)) in enumerate(stack.items()):
    y = 330 + i * 48
    badge(lx - 84, y, num, col)
    text(lx - 58, y + 6, f"{name}  ↔  {name}", 19, "start", "#111827", "bold")
text(lx, 540, "piny NIE mogą się", 15, "middle", RED, "bold")
text(lx, 560, "stykać ze sobą", 15, "middle", RED, "bold")

# ---------------------------------------------------------------- USB-A adapter + wires from the RP2040
AX0, AY0 = 120, 730
add(f'<rect x="{AX0}" y="{AY0}" width="300" height="150" rx="14" fill="#2563eb" stroke="#1e3a8a" stroke-width="4"/>')
add(f'<rect x="{AX0 + 70}" y="{AY0 + 62}" width="160" height="70" rx="6" fill="#e2e8f0" stroke="#64748b" stroke-width="3"/>')
add(f'<rect x="{AX0 + 92}" y="{AY0 + 86}" width="116" height="20" rx="3" fill="#334155"/>')
text(AX0 + 150, AY0 + 168 + 14, "adapter USB-A (gniazdo żeńskie)", 18, "middle", "#1e3a8a", "bold")
apins = [("VCC", RED), ("D−", "#f59e0b"), ("D+", GREEN), ("GND", BLACK)]
apos = {}
for i, (name, col) in enumerate(apins):
    x = AX0 + 45 + i * 70
    add(f'<rect x="{x - 11}" y="{AY0 - 12}" width="22" height="26" rx="4" fill="#facc15" stroke="#a16207" stroke-width="2"/>')
    text(x, AY0 + 40, name, 16, "middle", "#ffffff", "bold")
    apos[name] = (x, AY0 - 12)

# wires (D0 -> D+, D1 -> D-, 5V -> VCC, GND -> GND); 5V/GND go to the pin stubs on the bottom side
x, y = rp["D0"]
line([(x, y), (x - 70, y), (x - 70, 660), (apos["D+"][0], 660), apos["D+"]], GREEN, 6)
x, y = rp["D1"]
line([(x, y), (x - 50, y), (x - 50, 640), (apos["D−"][0], 640), apos["D−"]], "#f59e0b", 6)
x, y = rp["5V"]
line([(x, y), (x + 28, y), (x + 28, 690), (apos["VCC"][0], 690), apos["VCC"]], RED, 6, "14 8")
x, y = rp["GND"]
line([(x, y), (x + 48, y), (x + 48, 710), (apos["GND"][0], 710), apos["GND"]], BLACK, 6, "14 8")
text(AX0 + 345, 624, "przewody ok. 8 cm", 17, "start", "#0f172a", "bold")
text(AX0 + 345, 646, "(Dupont z żeńską końcówką", 15, "start", "#475569")
text(AX0 + 345, 666, "na pinach adaptera)", 15, "start", "#475569")
text(AX0 + 345, 700, "kreskowane = 5V i GND lutujesz", 15, "start", "#475569")
text(AX0 + 345, 720, "do końcówek pinów od spodu RP2040", 15, "start", "#475569")

# wire table
tx, ty = 560, 800
text(tx, ty, "Przewody z RP2040 do adaptera USB-A", 19, "start", "#0f172a", "bold")
for i, (a, b, col) in enumerate((("D0", "D+", GREEN), ("D1", "D−", "#f59e0b"),
                                 ("5V", "VCC", RED), ("GND", "GND", BLACK))):
    y = ty + 36 + i * 32
    line([(tx, y - 6), (tx + 44, y - 6)], col, 7)
    text(tx + 58, y, f"RP2040 {a}   →   adapter {b}", 18, "start", "#111827", "bold")
text(tx, ty + 178, "Kolejność pinów sprawdź po napisach na adapterze.", 15, "start", "#475569")

# ---------------------------------------------------------------- side view
SX0, SY0 = 1110, 170
text(SX0 + 200, SY0, "Widok z boku", 22, "middle", "#0f172a", "bold")
top_y, bot_y = SY0 + 110, SY0 + 250
add(f'<rect x="{SX0 + 40}" y="{top_y}" width="320" height="16" rx="3" fill="#16a34a"/>')
add(f'<rect x="{SX0 + 40}" y="{bot_y}" width="320" height="16" rx="3" fill="#dc2626"/>')
add(f'<rect x="{SX0 + 150}" y="{top_y - 30}" width="100" height="30" rx="5" fill="#cbd5e1" stroke="#64748b"/>')
add(f'<rect x="{SX0 + 150}" y="{bot_y - 30}" width="100" height="30" rx="5" fill="#cbd5e1" stroke="#64748b"/>')
for px in (SX0 + 62, SX0 + 338):
    add(f'<rect x="{px - 5}" y="{top_y - 8}" width="10" height="{bot_y - top_y + 42}" fill="#eab308" stroke="#a16207"/>')
    add(f'<rect x="{px - 14}" y="{bot_y - 22}" width="28" height="22" fill="#111827"/>')
text(SX0 + 380, top_y + 13, "nRF52840", 16, "start", "#15803d", "bold")
text(SX0 + 380, bot_y + 13, "RP2040", 16, "start", "#b91c1c", "bold")
line([(SX0 + 20, top_y + 16), (SX0 + 20, bot_y)], GREY, 2)
text(SX0 + 12, (top_y + bot_y) / 2 + 6, "6-7 mm", 15, "end", "#475569", "bold")
text(SX0 + 200, bot_y + 74, "pin: krótki koniec w RP2040 (lut od spodu),", 15, "middle", "#334155")
text(SX0 + 200, bot_y + 96, "czarny plastik na RP2040, nRF jak najwyżej", 15, "middle", "#334155")
text(SX0 + 200, bot_y + 118, "(lut od góry nRF, końcówki obciąć)", 15, "middle", "#334155")
text(SX0 + 200, bot_y + 150, "obie płytki: USB-C po tej samej stronie", 15, "middle", "#334155", "bold")

# ---------------------------------------------------------------- do / don't
bx, by = 1110, 700
add(f'<rect x="{bx}" y="{by}" width="440" height="250" rx="14" fill="#fff1f2" stroke="#fda4af" stroke-width="2"/>')
text(bx + 20, by + 36, "Uwaga", 20, "start", "#b91c1c", "bold")
for i, s in enumerate(("3V3 z 3V3 NIE łączyć (żadnych innych padów)",
                       "sprawdź, czy 5V nie styka się z GND",
                       "po złożeniu USB-C tylko do RP2040,",
                       "  nigdy do obu płytek naraz",
                       "najpierw wgraj firmware na obie płytki,",
                       "  potem lutuj (przycisk B na RP2040",
                       "  będzie pod nRF)")):
    text(bx + 20, by + 72 + i * 25, s, 15, "start", "#7f1d1d")

text(W / 2, H - 24, "Pełna instrukcja: docs/assembly.md  •  schemat techniczny: docs/images/wiring-diagram.png",
     14, "middle", "#64748b")
add("</svg>")
Path(__file__).resolve().parent.parent.joinpath("docs", "images", "soldering-pl.svg").write_text(
    "\n".join(out), encoding="utf-8")
