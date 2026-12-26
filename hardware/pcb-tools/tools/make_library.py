#!/usr/bin/env python3
"""Writes the shared symbols and footprints (lib/boodskap.kicad_sym, lib/boodskap.pretty).
Run it only to change the library. Sizes are in millimetres, from Seeed's KiCad boards:
https://github.com/Seeed-Studio/OPL_Kicad_Library (XIAO nRF52840 v1.3, Wio SX1262 for XIAO nRF52840 v1.3)."""
import pathlib, uuid
LIB = pathlib.Path(__file__).resolve().parent.parent / "lib"
u = lambda s: str(uuid.uuid5(uuid.NAMESPACE_URL, "boodskap-pcb/" + s))

XIAO = [  # number, name, type, side
    ("1", "D0", "bidirectional", "L"), ("2", "D1", "bidirectional", "L"), ("3", "D2", "bidirectional", "L"),
    ("4", "D3", "bidirectional", "L"), ("5", "D4", "bidirectional", "L"), ("6", "D5", "bidirectional", "L"),
    ("7", "D6", "bidirectional", "L"), ("15", "BAT+", "passive", "L"), ("16", "BAT-", "passive", "L"),
    ("14", "5V", "passive", "R"), ("13", "GND", "power_in", "R"), ("12", "3V3", "power_out", "R"),
    ("11", "D10", "bidirectional", "R"), ("10", "D9", "bidirectional", "R"), ("9", "D8", "bidirectional", "R"),
    ("8", "D7", "bidirectional", "R")]
WIO = [("1", "D0/BTN", "passive", "L"), ("2", "DIO1", "output", "L"), ("3", "RST", "input", "L"),
    ("4", "BUSY", "output", "L"), ("5", "NSS", "input", "L"), ("6", "RF_SW", "input", "L"), ("7", "NC1", "passive", "L"),
    ("14", "VIN", "passive", "R"), ("13", "GND", "power_in", "R"), ("12", "3V3", "power_in", "R"),
    ("11", "MOSI", "input", "R"), ("10", "MISO", "tri_state", "R"), ("9", "SCK", "input", "R"), ("8", "NC2", "passive", "R")]
FX = "(effects (font (size 1.27 1.27)))"
HID = "(effects (font (size 1.27 1.27)) (hide yes))"

def symbol(name, pins, fp, sheet, desc):
    n = max(sum(p[3] == s for p in pins) for s in "LR")
    top = 2.54 * (n // 2)
    out = [f'  (symbol "{name}" (exclude_from_sim no) (in_bom yes) (on_board yes)',
        f'    (property "Reference" "U" (at 0 {top + 3.81:.2f} 0) {FX})',
        f'    (property "Value" "{name}" (at 0 {top - 2.54 * n - 1.27:.2f} 0) {FX})',
        f'    (property "Footprint" "{fp}" (at 0 0 0) {HID})', f'    (property "Datasheet" "{sheet}" (at 0 0 0) {HID})',
        f'    (property "Description" "{desc}" (at 0 0 0) {HID})',
        f'    (symbol "{name}_0_1" (rectangle (start -8.89 {top + 2.54:.2f}) (end 8.89 {top - 2.54 * n:.2f}) (stroke (width 0.254) (type default)) (fill (type background))))',
        f'    (symbol "{name}_1_1"']
    k = {"L": 0, "R": 0}
    for num, nm, typ, side in pins:
        y = top - 2.54 * k[side]; k[side] += 1
        x, a = (-11.43, 0) if side == "L" else (11.43, 180)
        out.append(f'      (pin {typ} line (at {x} {y:.2f} {a}) (length 2.54) (name "{nm}" {FX}) (number "{num}" {FX}))')
    return "\n".join(out + ["    ))"])

(LIB / "boodskap.kicad_sym").write_text('(kicad_symbol_lib (version 20241209) (generator "boodskap") (generator_version "9.0")\n'
    + symbol("XIAO_nRF52840", XIAO, "boodskap:XIAO_nRF52840_Pins", "https://wiki.seeedstudio.com/XIAO_BLE/", "Seeed XIAO nRF52840, soldered by its own pins")
    + "\n" + symbol("Wio-SX1262_for_XIAO", WIO, "boodskap:Wio-SX1262_FaceDown", "https://wiki.seeedstudio.com/xiao_nrf52840&_wio_SX1262_kit_for_meshtastic/", "LoRa board of Seeed's XIAO nRF52840 kit, plugged on face down")
    + "\n)\n")

class Footprint:
    def __init__(s, name, desc): s.name, s.desc, s.items = name, desc, []
    def add(s, t): s.items.append("  " + t.replace("UUID", u(f"{s.name}{len(s.items)}")))
    def pad(s, n, x, y, size, drill, square=False):
        s.add(f'(pad "{n}" thru_hole {"rect" if square else "circle"} (at {x:.3f} {y:.3f}) (size {size} {size}) (drill {drill}) (layers "*.Cu" "*.Mask") (uuid "UUID"))')
    def line(s, x1, y1, x2, y2, layer="F.SilkS", w=0.15):
        s.add(f'(fp_line (start {x1:.3f} {y1:.3f}) (end {x2:.3f} {y2:.3f}) (stroke (width {w}) (type solid)) (layer "{layer}") (uuid "UUID"))')
    def rect(s, x1, y1, x2, y2, layer, w):
        s.add(f'(fp_rect (start {x1:.3f} {y1:.3f}) (end {x2:.3f} {y2:.3f}) (stroke (width {w}) (type solid)) (fill no) (layer "{layer}") (uuid "UUID"))')
    def text(s, t, x, y, size=1.0, layer="F.SilkS", rot=0):
        s.add(f'(fp_text user "{t}" (at {x:.3f} {y:.3f} {rot}) (layer "{layer}") (uuid "UUID") (effects (font (size {size} {size}) (thickness 0.15))))')
    def write(s, ref_y, model):
        s.add('(fp_text user "${REFERENCE}" (at 0 0 0) (layer "F.Fab") (uuid "UUID") (effects (font (size 1 1) (thickness 0.15))))')
        P = lambda k, v, y, layer, hide="": f'  (property "{k}" "{v}" (at 0 {y} 0) (layer "{layer}") {hide} (uuid "{u(s.name + k)}") (effects (font (size 1 1) (thickness 0.15))))'
        (LIB / "boodskap.pretty" / (s.name + ".kicad_mod")).write_text("\n".join([
            f'(footprint "{s.name}" (version 20241229) (generator "boodskap") (generator_version "9.0") (layer "F.Cu")', f'  (descr "{s.desc}")',
            P("Reference", "REF**", ref_y, "F.SilkS"), P("Value", s.name, 0, "F.Fab"), P("Datasheet", "", 0, "F.Fab", "(hide yes)"),
            P("Description", s.desc, 0, "F.Fab", "(hide yes)"), "  (attr through_hole)", *s.items,
            f'  (model "${{KIPRJMOD}}/lib/3d/{model}" (offset (xyz 0 0 0)) (scale (xyz 1 1 1)) (rotate (xyz 0 0 0)))', ")\n"]))

ROW, HALF = 7.62, 3 * 2.54
# XIAO, USB socket toward -y. The board is 17.78 x 20.96 mm.
f = Footprint("XIAO_nRF52840_Pins", "Seeed XIAO nRF52840 with its own pins, USB toward the top. Two extra holes take wire stubs from the BAT pads underneath")
for i in range(7):
    f.pad(i + 1, -ROW, -HALF + 2.54 * i, 1.7, 1.0, i == 0)
    f.pad(14 - i, ROW, -HALF + 2.54 * i, 1.7, 1.0)
# BAT pads of the XIAO are 2.03 x 1.02 mm, centred at x -4.445; BAT+ at y -0.318, BAT- at y -2.223.
# The holes are staggered along the pads, so that solder is less likely to join plus and minus.
f.pad(15, -3.85, -0.318, 1.5, 0.9); f.pad(16, -5.05, -2.223, 1.5, 0.9, True)
f.text("+", -2.3, -0.318, 1.0); f.text("-", -3.4, -2.4, 1.0)
w, h = 8.89, 10.48
for x in (-w, w): f.line(x, -h, x, h)
for a, b in ((-w, -4.6), (4.6, w)): f.line(a, -h, b, -h)
f.line(-w, h, w, h)
for x in (-4.6, 4.6): f.line(x, -h, x, -h + 3)
f.text("USB", 0, -h + 1.5, 1.0); f.text("XIAO nRF52840", 0, 3.2, 1.0)
f.rect(-w, -h, w, h, "F.Fab", 0.1); 
# Only the pin rows count as occupied: flat parts, at most 1.5 mm high, may stand under the XIAO
for s in (-1, 1): f.rect(s * ROW - 1.5, -HALF - 1.5, s * ROW + 1.5, HALF + 1.5, "F.CrtYd", 0.05)
# No ground copper under the Bluetooth antenna, at the end away from the USB socket
f.add(f'(zone (net 0) (net_name "") (layers "F.Cu" "B.Cu") (uuid "UUID") (name "BLE antenna") (hatch edge 0.5) (connect_pads (clearance 0)) (min_thickness 0.25) (keepout (tracks allowed) (vias allowed) (pads allowed) (copperpour not_allowed) (footprints allowed)) (fill (thermal_gap 0.5) (thermal_bridge_width 0.5)) (polygon (pts (xy -5.5 8.3) (xy 5.5 8.3) (xy 5.5 {h}) (xy -5.5 {h}))))')
f.write(-h - 2.4, "XIAO_nRF52840.step")

# Wio-SX1262 board, upside down on two 1x7 pin rows. Seen from above, its left and right are swapped:
# pins 1 to 7 (D0 side) are at +x and 14 to 8 (VIN side) at -x. Button end toward -y.
f = Footprint("Wio-SX1262_FaceDown", "LoRa board of the XIAO nRF52840 kit, plugged face down on two 1x7 2.54 mm pin rows, button end toward the top. Low parts fit under it")
for i in range(7):
    f.pad(i + 1, ROW, -HALF + 2.54 * i, 1.7, 1.0, i == 0)
    f.pad(14 - i, -ROW, -HALF + 2.54 * i, 1.7, 1.0)
w, t, b = 8.94, -10.59, 10.95
f.rect(-w, t, w, b, "F.SilkS", 0.15); f.rect(-w, t, w, b, "F.Fab", 0.1); # Only the two pin rows count as occupied: parts up to 6 mm high may stand between them
for s in (-1, 1): f.rect(s * ROW - 1.5, -HALF - 1.5, s * ROW + 1.5, HALF + 1.5, "F.CrtYd", 0.05)
f.text("LoRa FACE DOWN, BUTTON", 0, t + 1.0, 0.8)
f.write(t - 1.2, "Wio-SX1262_FaceDown.step")

# Row of holes for soldered wires, 2.54 mm apart (also takes a pin header)
for n in (2, 3, 4):
    f = Footprint(f"Wires_1x0{n}_P2.54mm", f"{n} holes for soldered wires or a 2.54 mm pin header")
    for i in range(n): f.pad(i + 1, 0, 2.54 * i, 1.7, 1.0, i == 0)
    e = 2.54 * (n - 1)
    f.rect(-1.27, -1.27, 1.27, e + 1.27, "F.SilkS", 0.15); f.rect(-1.27, -1.27, 1.27, e + 1.27, "F.Fab", 0.1)
    f.rect(-1.5, -1.5, 1.5, e + 1.5, "F.CrtYd", 0.05)
    f.items = f.items; f.write(-2.4, "none.step")
    p = LIB / "boodskap.pretty" / (f.name + ".kicad_mod")
    p.write_text("\n".join(l for l in p.read_text().splitlines() if "(model" not in l) + "\n")
