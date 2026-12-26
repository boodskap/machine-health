"""Vibration board for the sensing head. x and y are the head's own, seen from the parts' side; the machine is below.
The board lies flat on the magnet's steel back, so its underside has no copper within 13.5 mm of the middle."""
import math
from boardkit import Board, run
R = 17.0
b = Board("machine_health_head", "Vibration head", outline=[(R * math.cos(math.pi * i / 48), R * math.sin(math.pi * i / 48)) for i in range(96)], radius=0,
          holes=[(0, 0, 5.3)], keepouts=[(0, 0, 13.5, "bottom"), (0, 0, 5.8, "top")],
          texts=[(t, 12.9 * math.cos(math.radians(a)), 12.9 * math.sin(math.radians(a)), {"size": 0.8}) for t, a in zip(("DO", "DI", "CK", "CS", "G", "3V", "T", "G"), range(35, -36, -10))],
          notes=["Clamped by an M5 screw and nut between the magnet and a 10 mm washer. Nothing here is joined to the machine's metal.",
                 "Cable up to 1 m. The other ends of the series resistors are on the radio unit's board."])
b.flags = ["+3V3", "V_IO"]   # the supply comes in through the cable
# The vibration chip's pads are only 0.15 mm apart
b.clear, b.track, b.power_track = 0.15, 0.2, 0.25
b.solid = ("U1",)
C = "Cable to the radio unit"
b.add("J1", "Connector_Generic:Conn_01x08", "boodskap:Wires_Arc_1x08_R15mm", "CABLE",
      {1: "MISO", 2: "MOSI", 3: "SCK", 4: "CS", 5: "GND", 6: "+3V3", 7: "TEMP", 8: "GND"}, (0, 0), 0, "", "8 holes for soldered wires", C, bom=False)
V = "Vibration sensor"
b.add("U1", "Sensor_Motion:IIS3DWB", "Package_LGA:LGA-14_3x2.5mm_P0.5mm_LayoutBorder3x4y", "IIS3DWB",
      {1: "SDO", 2: "GND", 3: "GND", 4: None, 5: "V_IO", 6: "GND", 7: "GND", 8: "+3V3", 9: None, 10: None, 11: None, 12: "CS", 13: "SCK", 14: "MOSI"},
      (-8.6, 0.6), 0, "IIS3DWBTR", "Vibration sensor, 3 directions, LGA-14", V)
b.res("R1", "100", {1: "SDO", 2: "MISO"}, (-7.4, 7.0), 0, "0603", V)
# R2 is a bridge: ground passes under it, because the underside may have no copper here
b.res("R2", "0", {1: "V_IO", 2: "+3V3"}, (-8.8, -4.6), 0, "0805", V)
b.cap("C1", "100nF", {1: "V_IO", 2: "GND"}, (-12.2, -2.6), 180, "0603", "X7R 16 V", V)
b.cap("C2", "100nF", {1: "+3V3", 2: "GND"}, (-5.4, -5.6), 45, "0603", "X7R 16 V", V)
b.cap("C3", "10uF", {1: "+3V3", 2: "GND"}, (8.0, -5.4), 90, "0805", "X5R 10 V", V)
T = "Temperature of the machine's surface"
b.add("U2", "Sensor_Temperature:DS18B20Z", "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm", "DS18B20Z", {1: None, 2: None, 3: "+3V3", 4: "TEMP", 5: "GND", 6: None, 7: None, 8: None}, (0, -9.6), 90, "DS18B20Z+", "Digital thermometer, SO-8", T)
b.cap("C4", "100nF", {1: "+3V3", 2: "GND"}, (5.8, -10.0), 90, "0603", "X7R 16 V", T)
run(b)
