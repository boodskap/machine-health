#!/usr/bin/env python3
"""Writes simple 3D models of the XIAO and the LoRa board (needs: pip install cadquery).
Outlines are from Seeed's KiCad boards. Heights marked (est) are estimates: measure yours."""
import cadquery as cq, pathlib
OUT = pathlib.Path(__file__).resolve().parent.parent / "lib" / "3d"
C = lambda r, g, b: cq.Color(r / 255, g / 255, b / 255)
BLACK, PLASTIC, METAL, GOLD, WHITE = C(22, 24, 28), C(12, 12, 14), C(196, 199, 204), C(214, 176, 70), C(235, 236, 238)
def box(x, y, z, cx=0, cy=0, z0=0, r=0):
    b = cq.Workplane("XY").box(x, y, z, centered=(True, True, False)).translate((cx, cy, z0))
    return b.edges("|Z").fillet(r) if r else b
PCB = 1.2       # (est) thickness of the two boards
SPACER = 2.54   # black part of a pin row
SOCKET = 8.5    # (est) height of the sockets on the LoRa board
pins = [(s * 7.62, 7.62 - 2.54 * i) for s in (-1, 1) for i in range(7)]
def row(x): return box(2.5, 17.7, SPACER, x)

a = cq.Assembly(name="XIAO")   # y up here: USB toward +y
for x in (-7.62, 7.62): a.add(row(x), color=PLASTIC)
for x, y in pins: a.add(box(.64, .64, 1.9 + 1.6 + SPACER + PCB + .8, x, y, -1.6 - 1.9), color=GOLD)
z = SPACER
a.add(box(17.78, 20.96, PCB, z0=z, r=2), color=BLACK)
a.add(box(8.94, 7.3, 3.2, 0, 8.2, z + PCB, r=0) , color=METAL)       # USB-C, sticks out 1.4 mm
a.add(box(12.2, 10.4, 1.6, 0, -1.4, z + PCB, r=.6), color=WHITE)     # shield
a.add(box(3.2, 1.6, .9, -2, -9, z + PCB), color=C(50, 90, 190))      # Bluetooth antenna
for y, x in ((.318, -3.85), (2.223, -5.05)): a.add(box(.7, .7, SPACER + 1.6 + 1, x, y, -2.6), color=GOLD)
a.export(str(OUT / "XIAO_nRF52840.step"))

a = cq.Assembly(name="Wio")
for x in (-7.62, 7.62):
    a.add(row(x), color=PLASTIC); a.add(box(2.5, 17.8, SOCKET, x, 0, SPACER), color=PLASTIC)
top = SPACER + SOCKET
for x, y in pins:
    a.add(box(.64, .64, 1.9 + 1.6 + SPACER, x, y, -1.6 - 1.9), color=GOLD)
    a.add(box(.6, .6, 1.8, x, y, top + PCB), color=GOLD)
a.add(box(17.88, 21.54, PCB, 0, -.18, top, r=2), color=BLACK)
a.add(box(11, 11.6, 2.8, 0, -4.6, top - 2.8), color=METAL)           # radio module
a.add(box(7, 3.5, 3.5, 0, 9.2, top - 3.5), color=METAL)              # button
a.export(str(OUT / "Wio-SX1262_FaceDown.step"))
