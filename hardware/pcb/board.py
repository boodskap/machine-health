"""Machine health radio unit, board for the shared indoor case. x and y are the case's own (as in case.part.txt)."""
from boardkit import Board, run
b = Board("machine_health", "Machine health sensor board",
          outline=[(-32.4, 41.7), (-31.2, 41.7, .5), (-31.2, 44.2), (-25.2, 44.2), (-25.2, 41.7, .5), (32.4, 41.7), (32.4, 70.7), (-32.4, 70.7)],
          radius=0.6, holes=[(29.6, 43.9, 2.2), (-21.0, 43.9, 2.2), (-20.2, 59.6, 2.2)],
          notes=["Pins as in machine_health.ino: D6 thermometer in the head, D7 chip select of the vibration sensor. D0 stays free.",
                 "The head shares the radio's SPI lines behind 100 ohm resistors, so its cable does not disturb them."])
b.core(xiao=(4.5, 57.0), wio=(23.1, 57.0), rot=0, d0=None, d6="TEMP_IN", d7="CS_IN")
b.battery(plug=(-29.2, 48.0), fet=(19.6, 64.2), res=(24.4, 64.2))
b.radio_caps(c10u=(19.6, 60.4), c100n=(24.4, 60.4))
H = "Cable to the sensing head, up to 1 m"
b.jst("J2", "XH", 8, "HEAD", {1: "HEAD_3V3", 2: "GND", 3: "HEAD_SCK", 4: "GND", 5: "HEAD_MISO", 6: "HEAD_MOSI", 7: "HEAD_CS", 8: "HEAD_TEMP"}, (-28.3, 66.3), 0,
      {1: "3V", 2: "G", 3: "CK", 4: "G", 5: "DO", 6: "DI", 7: "CS", 8: "T"}, H)
b.res("R2", "47", {1: "+3V3", 2: "HEAD_3V3"}, (-28.6, 57.6), 90, block=H)
b.cap("C3", "10uF", {1: "HEAD_3V3", 2: "GND"}, (-25.6, 57.6), 90, kind="X5R 10 V", block=H)
b.res("R3", "100", {1: "LORA_SCK", 2: "HEAD_SCK"}, (-16.0, 56.0), 90, block=H)
b.res("R4", "100", {1: "LORA_MISO", 2: "HEAD_MISO"}, (-13.4, 56.0), 90, block=H)
b.res("R5", "100", {1: "LORA_MOSI", 2: "HEAD_MOSI"}, (-10.8, 56.0), 90, block=H)
b.res("R6", "100", {1: "CS_IN", 2: "HEAD_CS"}, (-8.2, 56.0), 90, block=H)
b.res("R7", "100", {1: "TEMP_IN", 2: "HEAD_TEMP"}, (-5.6, 59.6), 90, block=H)
b.res("R8", "4.7k", {1: "HEAD_3V3", 2: "HEAD_TEMP"}, (-8.2, 51.0), 90, block=H)
b.res("R9", "100k", {1: "+3V3", 2: "CS_IN"}, (-11.6, 49.0), 90, block=H)
run(b)
