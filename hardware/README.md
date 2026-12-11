# HRT carrier PCB

A 50 × 70 mm board that the ESP32-S3 dev board plugs into, with the TRS MIDI in and out jacks, the H11L1 opto, the pairing button and a header for a panel button. It is laid out for **milling on double-sided copper-clad**: everything is through-hole and soldered on the bottom, and the holes aren't plated.

| Top (GND plane) | Bottom (traces) |
|---|---|
| ![Top copper](pcb_top.png) | ![Bottom copper](pcb_bottom.png) |

Both pictures look down through the board from the top. The top one has the part outlines (grey) and labels (yellow); the bottom one is the copper alone, so nothing covers its traces.

## Before milling: check these on the real parts

| Check | Assumed in the design | If it's different |
|---|---|---|
| Distance between the dev board's two pin rows, center to center | 25.4 mm (from the board's 28 mm width) | Change `DEV_ROW_SPACING` in `generator/design.py` and run `build.sh` |
| Where the pins sit along the dev board | Centered on the 57 mm PCB, so the last pin (GND) is about 1.8 mm from the USB end | Only moves where the USB ports land against the bottom edge |
| The TRS jacks' pin positions | The Amazon PJ-307-style 5-pin jacks as measured for The_SynthNES: sleeve at the front center, tip and ring 5 mm back at ±5 mm, switch pins 10 mm back at ±2.5 mm | Edit `kicad/hrt.pretty/Jack_3.5mm_PJ-307_5pin.kicad_mod` |

Which side of the jack is the tip doesn't matter: MIDI in takes either way round, and MIDI out's Type A/B setting in menuconfig swaps tip and ring if the guess is wrong.

## Milling

| Item | Value |
|---|---|
| Copper | Double-sided. Bottom: traces and pads. Top: one GND plane, cleared 0.6 mm around every hole. |
| Traces, gaps | 0.6 mm traces, 0.4 mm isolation; copper stays 0.6 mm in from the board edge |
| Pads | At least 2 mm |
| Drills | 0.8 mm (resistors, diodes, capacitor, opto socket, vias), 1.0 mm (sockets, header, button), 1.7 mm (jacks), 3.2 mm (mounting holes) |
| Files | `gerber/HRT-B_Cu.gbl`, `gerber/HRT-F_Cu.gtl`, `gerber/HRT-Edge_Cuts.gm1`, `gerber/HRT.drl` |

- The bottom layer is drawn as seen from the top, as Gerbers always are; mirror it for milling the bottom (FlatCAM's double-sided tool does this).
- **Antenna area:** the top 13 mm of the board from 18 mm in from the left edge across to the right edge (the bare rectangle at the top right in the pictures) must be bare on **both** sides, or the Bluetooth range suffers. The Gerbers have no copper there, but isolation milling alone leaves it: clear it with the mill, or score round it and peel the copper off.
- Copper areas that aren't connected to anything (between traces on the bottom) are left on purpose; isolation milling leaves them anyway, and they do no harm at MIDI speeds.

## Assembly

1. **Four wire vias** join GND on the two sides. Push a bit of wire (a resistor lead offcut) through each and solder both ends: at (14.0, 20.5), (12.75, 38.75), (15.5, 61.5) and (26.0, 67.25) mm from the top-left corner. They're the small pads with no part: below the panel button header, below the opto, between the MIDI OUT jack and its resistors, and under the dev board near its GND pin.
2. The low parts: the BAT85 diodes (band = cathode, the square pad), the resistors and the capacitor, standing upright.
3. The DIP-6 socket for the H11L1 (notch toward the top), the button and the header.
4. The two 1 × 22 female sockets for the dev board. Plug the dev board into them while soldering, so they line up.
5. The jacks last.

The dev board sits about 11 mm above the carrier on its sockets, so the M3 screw in the middle goes in before the dev board does. The screw at the top right is near the antenna: use nylon there.

## Parts

| Ref | Part | Notes |
|---|---|---|
| U1 | ESP32-S3-WROOM-1 N16R8 dev board, two USB-C | In two 1 × 22 female 2.54 mm sockets |
| U2 | H11L1 | In a DIP-6 socket |
| D1–D4 | BAT85 Schottky diode | The MIDI in bridge. 1N4148 works too, with less margin for 3.3 V senders. |
| R1 | 220 Ω | |
| R2 | 1 kΩ | |
| R3, R4 | 22 Ω | |
| C1 | 100 nF ceramic, 2.5 mm pitch | |
| J1, J2 | 3.5 mm TRS jack, PJ-307-style 5-pin | MIDI IN, MIDI OUT |
| J3 | 1 × 2 pin header | For a panel pairing button, in parallel with SW1 |
| SW1 | 6 mm tactile switch | Pairing button |

`HRT_BOM.csv` has the same list from the schematic.

## Firmware settings for this board

The firmware's defaults match: MIDI out tip on GPIO14 and ring on GPIO13, MIDI in on GPIO18, the pairing button on GPIO4, the LED on GPIO48.

## Files

| Path | What it is |
|---|---|
| `build.sh` | Regenerates everything from `generator/design.py`, runs KiCad's ERC and DRC (including schematic-to-PCB parity), and writes the milling files, schematic PDF, BOM and pictures. Needs KiCad 10, numpy and Inkscape. |
| `generator/` | `design.py` (parts, nets, positions, milling rules), `make_footprints.py` (the dev board socket), `make_pcb.py` (placement, a small grid router, wire vias, pours), `make_sch.py` (schematic), `tidy_silk.py` (moves every label to a free spot clear of pads, outlines and other labels; it works on the board file, so it can also be run after editing in KiCad). Adapted from The_SynthNES's generator. |
| `kicad/` | The KiCad project: open `HRT.kicad_pro`. The board now has edits made in KiCad (the logo and the name), which `build.sh` would overwrite: export from the board as it is, and move those edits into the generator before running `build.sh` again. |
| `gerber/` | Milling files |
| `HRT_schematic.pdf`, `HRT_BOM.csv` | Schematic and parts list |
