# Machine Health Sensor

A battery sensor that you can print and build yourself, for motors, pumps, fans and gearboxes. It feels how a bearing housing shakes and how warm it is, learns what is normal for that machine, and tells you when that changes.

![Cutaway of the sensing head on a bearing housing, joined by a cable to the radio unit on a steel frame](docs/images/cutaway.png)

The vibration board, in the head:

![Top and bottom of the round vibration board](docs/images/pcb_head.png)

![The round vibration board with its parts](docs/images/pcb_head_assembled.png)

The radio unit's board:

![Top and bottom of the radio unit's board](docs/images/pcb.png)

![The radio unit's board with the radio boards on it](docs/images/pcb_assembled.png)

It is made for places with many ordinary machines and no monitoring yet: factories and workshops, food and textile plants, water and sewage works, buildings with pumps and air handlers, farms, and cold stores.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.

> [!CAUTION]
> **What it must not be used for**
>
> - **Never to protect a machine or a person.** It looks every five minutes, and a radio message can get lost. It can't replace a trip switch, an emergency stop, a certified alarm or an inspection.
> - **Never in an explosive area.** Fuel, gas, solvent, flour, coal, wood dust or sewage gas may be near many machines. Nothing here is certified for that. Do not fit it to a flameproof motor either.
> - **Never fit, move or touch it while the machine can turn.** Stop the machine and lock its supply off, so that nobody can start it.
> - **Only with the owner's permission,** and on machines whose maker or service contract allows it.

## What it does

- **Measures two kinds of shaking.** *Vibration* in mm/s, from 10 to 1000 Hz, rises with imbalance, a bent shaft, bad alignment and loose feet. *Bearing vibration* in g, above 2 kHz, often rises first when a rolling bearing wears or runs dry.
- **Measures the temperature** of the bearing housing.
- **Learns what is normal** during the first four hours of running, and warns when the machine moves away from it. You need no tables.
- **Counts running time,** and reports when the machine starts and stops.
- **Runs for about a year on one charge,** by calculation. The battery pack snaps out and charges from any USB-C charger. [More below](#battery).
- **Uses the home receiver or LoRaWAN.** It reports to the [LoRa Receiver](https://github.com/boodskap/lora-receiver), which can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform. It can also report to a LoRaWAN gateway. You can switch later without opening it.

```mermaid
flowchart LR
  B[Bearing housing] --> H[Sensing head]
  H -- cable --> U[Radio unit]
  U -- LoRa --> R[Home receiver]
  U -- LoRaWAN --> G[Gateway and network server]
  R -- Wi-Fi --> S[Boodskap]
  G --> S
```

## How it fits together

![Exploded view of the sensing head and the radio unit with every part named](docs/images/exploded.png)

It comes in two parts, for two reasons. A lithium cell must not sit on a hot bearing, and a small, light, stiff head follows fast shaking better than a whole box would.

- **The sensing head** (40 mm across, 28 mm high) sits on the machine. A steel screw clamps its round board flat onto the magnet's steel back, so the printed cap carries none of the measurement.
- **The radio unit** (84 × 75 × 24 mm) hangs on a wall, or on a steel frame with the optional magnet plate, up to 1 m of cable away.

The pictures are drawn from the 3D model. Small details on the bought boards are simplified. The antenna, small screws and the inner wires are not drawn, and neither is the safety cord, which you must fit.

## Parts and cost

About **₹5,300** in parts for one sensor, before delivery, tax, and the making of the two circuit boards. We have no price for those yet. The receiver is separate, costs about ₹3,100, and serves many sensors. Prices were seen in December 2026. "Est." marks our estimates.

| Part | About ₹ |
|---|---|
| **Sensing head** | |
| ST IIS3DWB vibration chip (IIS3DWBTR). [DigiKey UK](https://www.digikey.co.uk/en/products/detail/stmicroelectronics/IIS3DWBTR/11591044) showed about £17. We found no price in rupees | 2,000 (est.) |
| DS18B20Z+ thermometer chip, SO-8 ([LionCircuits](https://lioncircuits.com/parts/DS18B20Z%2B)) | 518 |
| Neodymium pot magnet, 25 mm across, 8 mm high, countersunk hole for M5. [Supermagnete](https://supermagnete.nl/eng/pot-magnets-with-countersunk-hole/countersunk-pot-magnet-25mm_CSN-25) lists one that holds about 19 kg. No Indian shop with this exact size is confirmed | 250 (est.) |
| M5 × 30 countersunk screw, M5 nut, M5 lock nut, one 10 mm and two 25 mm M5 washers, all stainless. For [fixing with a bolt](#fitting-it-to-a-machine), 40 mm of M5 threaded rod in place of the screw | 60 (est.) |
| 8 thin wires with silicone or PTFE insulation, up to 1 m, in a heat-proof sleeve under 5 mm across | 250 (est.) |
| Steel safety cord, 1 to 2 mm, with two clamps | 80 (est.) |
| **Radio unit** | |
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, at most 50.5 mm long over everything ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| TP4056 charger board, USB-C, with protection ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb). Nobody has made or tested that one yet | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| Screws: 3 pan head and 4 countersunk M2.5 × 8, three M2 × 5 | 40 (est.) |
| About 60 g of PETG and 20 g of ASA filament | 100 (est.) |
| **Magnet plate, optional:** three more pot magnets, three M5 × 20 countersunk screws with lock nuts, two M4 × 16 and two M3 × 16 screws with nuts | 850 (est.), not in the sum |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

**The vibration chip can't be soldered by hand.** Its pads are half a millimetre apart and hidden under it. Let the board maker fit it. For tests on the table, ST sells the same chip on a small kit board, STEVAL-MKI208V1K, but that board does not fit the head.

We could not open ST's own datasheet pages. The chip's figures here come from distributors' pages and from [ST's own driver](https://github.com/STMicroelectronics/iis3dwb-pid). Check them against the datasheet before you build on them.

## Printing

> [!TIP]
> Measure your magnet, spring contacts, charger board and battery cell first. Sellers do not state every size. The numbers to change are in [`hardware/source`](hardware/source). The pack is made for a cell of 50 × 34 × 10 mm and leaves about 2 mm above it, because these cells swell a little with age. Do not press in a larger one.

Nothing needs supports, and the files already lie the right way up. Use 0.2 mm layers.

| File in [`hardware/stl`](hardware/stl) | Material | Walls and infill |
|---|---|---|
| `case.stl`, `lid.stl` | PETG | 4 walls |
| `pack_shell.stl`, `pack_cover.stl` | PETG | 4 walls |
| `head_cap_ASA.stl` | **ASA**, never PLA or PETG, because the head gets hot | 6 walls, 100 % |
| `magnet_plate_optional.stl` | PETG or ASA | 6 walls, 50 % |

The two 3MF files in [`hardware`](hardware) hold one plate for each material. [`machine_health.step`](hardware/machine_health.step) and [`sensing_head.step`](hardware/sensing_head.step) are for changing the parts in a CAD program.

**Strength, by calculation only.** A 40 N pull on the cap's cable arm at 80 °C leaves a safety factor of about 2.5 in a typical ASA print, but a poorly printed cap could break at that load. The magnet plate, pulled off with 100 N at 40 °C, has about 2.7. Neither covers years of shaking. If the cap breaks, the board stays clamped to the magnet by steel.

## Wiring

![Wiring diagram with every part named](docs/images/wiring.png)

There is a [PDF for printing](docs/wiring_diagram.pdf). Use the two [circuit boards](#circuit-boards) if you can. The head always needs its board. The radio unit can also be wired by hand:

| Head's cable | To | Through |
|---|---|---|
| 3V | 3V3 | 47 Ω, with 10 µF from the head's side to GND |
| G, G | GND | |
| CK | D8 | 100 Ω |
| DO | D9 | 100 Ω |
| DI | D10 | 100 Ω |
| CS | D7 | 100 Ω. Also 100 kΩ from D7 to 3V3 |
| T | D6 | 100 Ω. Also 4.7 kΩ from T to the head's 3V |

Battery pack + and − go to the BAT+ and BAT− pads under the XIAO.

> [!IMPORTANT]
> **Hand wiring: cut the XIAO's D0 pin before you join the two boards.** The radio board has a button from D0 to GND and a 10 kΩ resistor from D0 to 3V3.
>
> 1. D0 is the first pin on the left with the USB socket at the top. Cut it flush with its black strip, so that it can't enter the radio board.
> 2. Join the boards. With no battery and no USB, measure between D0 and 3V3 on the XIAO. If the meter shows about 10 kΩ, the pin still touches.
>
> Solder the BAT lead before the radio board covers the pads.

D8, D9 and D10 are shared with the radio. The program keeps the head's chip silent while the radio works. The resistors keep the long cable from disturbing them both. Twist CK with one G wire, and 3V with the other.

## Circuit boards

> [!IMPORTANT]
> These boards have been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review them before you order.

**Try the shapes on paper first.** Print the paper templates on A4 at 100 % ("Actual size"): [Machine health sensor board](hardware/pcb/fabrication/machine_health_paper_template.pdf), [Vibration head](hardware/pcb-head/fabrication/machine_health_head_paper_template.pdf). Check the rulers, stick each page on card, cut it out and lay it where the board goes. They show the outline, the screw holes and the height, not the circuit.

**The vibration board** is 34 mm across and sits in the head. **The radio unit's board** is 65 × 29 mm. The pictures of the boards are [at the top of this page](#machine-health-sensor).

The files are in [`hardware/pcb-head`](hardware/pcb-head) and [`hardware/pcb`](hardware/pcb): KiCad 9 projects, and in `fabrication` the Gerber files, parts lists, placement files, schematics and assembly drawings. Order both with 2 layers, 1.6 mm, lead-free finish. The round one needs a material for hot places (Tg 150 °C or more) and tracks of 0.15 mm spacing. The shops' part numbers are left empty, because we could not check them. Look at the maker's preview for the direction of each part.

- The underside of the round board has **no copper where the magnet touches it**, so the electronics have no contact with the machine's metal. Keep it that way: no scratches, and no longer pins there.
- On the radio unit's board a transistor protects the XIAO against a reversed battery, and D0 isn't joined to the LoRa board, so **the D0 pin stays whole**.
- Measure your radio kit first. The height of its sockets and pins is our estimate. Compare the pins of your SS8550 transistor with the parts list too.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0** and **OneWire**. OneWire may print a "fallback mode" warning for this board, which is expected.
3. Open `firmware/machine_health`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

A green blink means that the radio works. Five red ones mean that it was not found.

## Putting it together

First load the firmware, and try everything on the table. Hold the head against something that hums, such as a running fan's housing.

**The radio unit**

1. Solder the small parts and the sockets, or have the board maker do it.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Put the XIAO on with these wires through the two inner holes, plus to plus. Solder the 14 pins and the two wires, and cut them short.
3. Solder two 1 × 7 pin rows for the LoRa board. Plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
4. Before any power, check with a meter that BAT+ and GND, 3V3 and GND, 5V and GND, and the head's 3V and G are not joined.
5. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening.
6. Screw the board onto the three posts with **M2 × 5 mm screws**. Longer ones can come through the floor.
7. Wire the pack: cell red to B+, black to B−, OUT+ and OUT− to the flat half of the contacts. Keep the cell's bare wires apart all the time, and do not solder onto the cell itself. Hold the cell with one strip of thin foam tape.
8. **Before you glue the pack's contacts, check with a meter that plus meets plus, and that the magnets attract.** Then glue it, and screw on the pack's cover.
9. Check plus and minus of the battery lead with a meter, and only then plug it into J1.

**The sensing head**

1. Solder the 8 wires into the round board from the parts' side. Cut the ends flush underneath. Check each wire with a meter, also against its neighbours.
2. Lay the board on the magnet's steel back, parts up. Put the M5 × 30 screw through from the magnet's face. Its head must sit a little below that face.
3. Add the 10 mm washer and the nut, with a drop of medium thread lock. Hold the board, and tighten gently, about 1 Nm. It must not turn or bend. Check with a meter that the screw is not joined to G or 3V.
4. Add a 25 mm washer. Lead the cable out where the cap's slot will be, put on the cap, the other 25 mm washer and the lock nut. Tighten it until the cap no longer turns.
5. Tie the cable to the cap's arm with a cable tie in the two notches. **A pull must reach the tie and never the solder.**
6. Fill the slot and the gap round the board from below with neutral-cure silicone. Vinegar-smelling silicone eats copper. Leave the magnet's face clean.
7. Bring the other end into the case through its hole. Put a cable tie round it just inside the wall, and fit the 8-pin plug. **Compare the letters on both boards.** The order differs between them.

## Fitting it to a machine

> [!WARNING]
> Stop the machine, lock its supply off, and make sure that it can't turn, before you go near it. Never take off a guard to fit the head. If the only good place is behind a guard, let the people who maintain the machine do it.

1. **Find the place.** Choose bare metal as close to the bearing as possible, thick and stiff. Thin covers, fan cowls and cooling fins ring by themselves. The surface must stay below about 80 °C, because ordinary neodymium magnets lose their strength above that. A bearing housing that is always hotter needs another sensor.
2. **Flat steel or cast iron:** scrape off thick paint and dirt on a spot 40 mm across. Set the magnet down at one edge and roll it flat. It snaps on hard enough to hurt a finger and to damage the chip. Then try to push it sideways and turn it. If it moves, use a bolt.
3. **A bolt holds best and measures best.** Use it for strong shaking, for aluminium and stainless steel, and overhead. You need a threaded hole that is **already there**, such as a spare lifting or cover hole, with an M5 adapter if needed. Drilling a housing or a motor can ruin it and end its warranty. Take a 40 mm piece of stainless M5 threaded rod in place of the countersunk screw, and turn it at least 8 mm into the machine, with thread lock. The magnet, the board and the lower nut go onto it, so the nut presses them all onto the machine. Leave the magnet in even on aluminium: without its 8 mm the cap would touch the machine.
4. **Round or non-magnetic housing without a hole:** have a flat steel disc, 40 mm across and at least 5 mm thick, glued on with structural epoxy for hot metal. The magnet sits on that.
5. **Always fit the safety cord,** from the hole in the cap's arm to something that can't come loose. Keep it and the cable **so short that neither can reach the shaft, the coupling, a belt or a fan**, even if the head falls off. Tie the cable every 200 mm.
6. **Put the radio unit where it is cool:** below 40 °C, dry and out of oil spray, on a wall or a frame. Use **all four** screw holes: two 4 mm pan head screws behind the pack, and two 3.5 mm countersunk ones at the ends of the electronics bay, which go in before the electronics. On clean steel you can use the magnet plate and fit a cord to it as well. A closed steel cabinet blocks the radio.
7. Start the machine and look at the readings.

The case is for indoor use. It is not sealed against water jets, and washing down with a hose will ruin it.

> [!WARNING]
> **Strong magnets.** Keep them away from people with a pacemaker or another implant, and from bank cards. Two of them can jump together and pinch skin or break. If a child swallows more than one, go to a hospital at once.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The sensor has its own card there.
2. **Look at the machine first.** Learning takes whatever it finds as normal. If a bearing is already worn, a worn bearing becomes normal. Best is to learn soon after a service.
3. Let the machine work as it usually does, with its usual loads. The sensor learns from 48 looks while the machine runs, which is at least four hours in all. Stops in between don't matter. `learning` then goes from 1 to 0.
4. If you know the highest vibration that your machine's maker allows, set `high_vibration` too. It works from the first minute.

After a repair, a move, or a new speed, set `learn` to 1 again.

| Name | Meaning |
|---|---|
| `alarm` | too much shaking or too warm |
| `running` | whether the machine runs |
| `vibration_mms` | vibration, 10 to 1000 Hz, RMS, of the direction that shakes most |
| `bearing_vibration_g` | vibration above 2 kHz, RMS |
| `temperature_c` | the housing under the head |
| `run_time_min` | how long the latest run has lasted, or did last |
| `learning` | whether it is still learning |
| `sensor_fault` | the head does not answer properly. Missing readings are left out and never made up |
| `battery_mv`, `battery_low` | its battery |

It reports every hour. When the machine starts or stops, an alarm starts or ends, or a fault appears, it reports within about five minutes.

### Settings

| Name | First value | Meaning |
|---|---|---|
| `period_s` | 3600 | Time between reports |
| `learn` | 1 | 1 starts learning. It goes back to 0 by itself |
| `warn_percent` | 160 | Warn above this share of normal |
| `high_vibration` | 0 | Warn above this in any case, in 1/100 mm/s: 710 is 7.1 mm/s. 0 is off |
| `alarm_delay_min` | 15 | How long it must last |
| `high_c` | 75 | Too warm above |
| `sensitivity` | 6 | For telling that the machine runs. 1 needs 3 mm/s, 6 needs 0.5, and 10 needs 0.1 |

Change them on the receiver's web page, over LoRaWAN, or by USB: connect the XIAO, open the Arduino IDE's Serial Monitor with line ending "New Line", and type `help`.

If `running` stays 0 on a smooth machine, raise `sensitivity`. If it stays 1 while the machine stands, its neighbours are shaking it, so lower it.

## How it decides

Every five minutes the chip takes 26,667 samples a second for one second, in three directions, after a short pause for the filters.

- **The limit** for each of the two vibrations is the largest of three: normal × `warn_percent`, the highest value seen while learning + 25 %, and normal + 0.5 mm/s (or + 0.05 g). The last one keeps very smooth machines quiet.
- **An alarm** needs three looks in a row over a limit while the machine runs. It ends after three below 90 % of it.
- **A stop doesn't clear it.** The alarm stays until the machine has run normally again, or has learned again.
- **Heat** needs two looks above `high_c`, and ends 5 °C below it. It counts while the machine stands too.
- **Shaking harder than the chip can measure** (16 g) counts as too much.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The firmware is set to India's IN865 band.

1. Over USB, type `show` to see the DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. To change a setting, send a downlink on port 1, such as `{"high_c": 70}`. `{"link": "receiver"}` goes back to the home receiver.

## Battery

**Expected life: about a year on one charge.** This is a calculation and not a measurement. It takes about 3.4 mAh a day from about 1500 usable mAh: roughly 1 for the looks, 0.6 for sleeping, 0.2 for the reports and 1.6 for the cell's own loss. A machine that starts and stops often, a weak radio link and a hot place shorten it. There is no solar panel, because machine rooms are too dark for one.

1. Press the button at the pack's end toward the pack, and lift that end out. **Do it only if you can reach the unit safely while the machine runs, or stop the machine first.**
2. Charge the pack away from the machine, with a standard USB-C cable and charger, at room temperature. It takes two to three hours.
3. Tabs in first, then press the other end down until it clicks.

The sensor does not watch while the pack is out. A second pack makes that short. What it has learned stays.

> [!WARNING]
> - Charge where you can see it, on a hard surface. The charger gets warm, so keep its slots open.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Do not use a swollen, dented or unprotected cell.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## Limits and cautions

- **A quiet sensor is no promise.** A crack, a sudden seizure, loss of oil or an electrical fault may give no sign, or show it between two looks. Keep the maintenance plan and the machine's own protection.
- **It says that something changed, not what.** Let someone who knows machines find the cause.
- **It gives no ISO 20816 or ISO 10816 class.** The band is similar, but those standards ask for tested instruments and set positions. The mm/s here have only been checked with made-up signals on a computer.
- **Slow machines:** below about 600 turns a minute the shaking falls under 10 Hz, and this sensor misses it. It also doesn't suit machines that run for a few minutes at a time.
- **Changing speed or load** changes the vibration. For a drive with variable speed, learn over all speeds, and expect a coarser warning.
- **The magnet changes the high frequencies.** Paint, dirt or a rough surface can weaken them a lot. Compare readings only on the same spot, and learn again after you move the head.
- **The temperature** is that of the housing under the head, some degrees below the bearing itself.
- **Big drives** nearby can disturb the cable. If `sensor_fault` comes and goes, shorten the cable and move it away from motor cables.
- **Privacy and security.** Readings to the home receiver are signed, so they cannot be forged without your key, but they are not encrypted. LoRaWAN encrypts them.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the machine health sensor and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 270 x 270 x 90 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

**Untested so far:** the print, both circuit boards, the 1 m cable at 4 MHz, the measured mm/s and g against a calibrated instrument, the magnet's grip on a shaking machine, the head at 80 °C, how well learning separates good from bad bearings, the radio range between machines, and the battery life.

- **Calibrate it on a shaker table** against a reference accelerometer, from 10 Hz to 6 kHz, with magnet and with bolt. Find the head's own ringing frequency.
- **Record real machines,** good and failing, for months. Set `warn_percent` and the frequency limits from those recordings, and count the false alarms.
- **Send more than two numbers:** a spectrum, or the bearing's known defect frequencies, on demand or over Bluetooth.
- **A sealed head in metal,** potted, with a moulded cable and an M12 plug, tested for heat, oil, water jets (IP67) and vibration (IEC 60068-2-6). Magnets of a high-temperature grade would allow hotter housings.
- **One board with its own certified radio module** in place of the bought boards, and charging that watches the cell's temperature.
- **Its own secret key for each unit,** in place of the one in `config.h`.
- **Standards to look at:** ISO 20816 for vibration limits, ISO 2954 for the instrument, ISO 5348 for mounting accelerometers, ISO 13373 for condition monitoring, IEC 61000-6-2 and -6-4 for industrial electromagnetic noise. Explosive areas need a separate design and certificate (IEC 60079, PESO in India).
- **Approvals to look at in India:** WPC equipment type approval for the radio, and BIS certification for the lithium cell (IS 16046). Transport tests for lithium cells (UN 38.3) apply too. Other countries have their own, such as CE and FCC. Check the current rules with a test laboratory.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/machine_health`](firmware/machine_health) | The program. `vibration_math.h` turns samples into mm/s and g, `machine_watch.h` learns and decides, `iis3dwb.h` talks to the chip. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model in `source`, the circuit boards in `pcb` and `pcb-head`, and in `pcb-tools` the scripts that built the round one |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The 3D models of the boards' standard parts come from KiCad's library (CC BY-SA 4.0 with an exception for designs). The program uses [RadioLib](https://github.com/jgromes/RadioLib) and [OneWire](https://github.com/PaulStoffregen/OneWire), which have MIT-style licenses too.
