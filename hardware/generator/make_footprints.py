"""Writes the ESP32-S3 dev board socket footprint into ../kicad/hrt.pretty.

The board (two USB-C, WROOM-1 N16R8, 'ESP32 S3 Development Board' datasheet):
57 x 28 mm PCB, the module's antenna 6 mm past the top end, 2 x 22 pins.
Origin = centre of the PCB, antenna end up (-Y), USB end down (+Y).
J1 (3V3 ... 5Vin GND) is the left row, pads 1-22 top to bottom;
J2 (GND TX RX ... 19 GND GND) is the right row, pads 23-44 top to bottom.
ASSUMED, not measured: rows 25.4 mm apart, pins centred along the PCB.
"""
from design import DEV_ROW_SPACING, DEV_W, DEV_L, DEV_ANT, DEV_PINS, PAD_D, PAD_DRILL_HDR

PITCH = 2.54
half = DEV_ROW_SPACING / 2
y0 = -(DEV_PINS - 1) * PITCH / 2
lines = []
def ln(layer, x0, y0_, x1, y1, w=0.12):
    lines.append(f'  (fp_line (start {x0:.3f} {y0_:.3f}) (end {x1:.3f} {y1:.3f}) (stroke (width {w}) (type solid)) (layer "{layer}"))')
def rect(layer, x0, y0_, x1, y1, w=0.12):
    ln(layer, x0, y0_, x1, y0_, w); ln(layer, x1, y0_, x1, y1, w); ln(layer, x1, y1, x0, y1, w); ln(layer, x0, y1, x0, y0_, w)

W2, L2 = DEV_W / 2, DEV_L / 2
for layer in ('F.Fab', 'F.SilkS'):
    rect(layer, -W2, -L2, W2, L2)
rect('F.Fab', -9, -L2 - DEV_ANT, 9, -L2)                 # antenna part of the module
rect('F.SilkS', -9, -L2 - DEV_ANT, 9, -L2)
rect('F.Fab', -9.5, L2 - 7.5, -1.0, L2 + 0.6)            # USB-C ports (approximate)
rect('F.Fab', 1.0, L2 - 7.5, 9.5, L2 + 0.6)
# Courtyard: only the two socket strips touch the carrier; the dev board itself
# sits about 11 mm up, so low parts (and a screw) can go underneath it.
for sx in (-half, half):
    rect('F.CrtYd', sx - 1.5, y0 - 1.5, sx + 1.5, -y0 + 1.5, 0.05)

pads = []
for i in range(DEV_PINS):
    y = y0 + i * PITCH
    for num, x in ((i + 1, -half), (i + 1 + DEV_PINS, half)):
        shape = 'rect' if num == 1 else 'circle'
        pads.append(f'  (pad "{num}" thru_hole {shape} (at {x:.3f} {y:.3f}) (size {PAD_D} {PAD_D}) (drill {PAD_DRILL_HDR})'
                    f' (layers "B.Cu" "B.Mask"))')

texts = [
    f'  (fp_text reference "REF**" (at 0 {L2 + 2.5:.2f} 0) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))',
    f'  (fp_text value "ESP32-S3 dev board" (at 0 0 90) (layer "F.Fab") (effects (font (size 1 1) (thickness 0.15))))',
    f'  (fp_text user "ANTENNA" (at 0 {-L2 - DEV_ANT / 2:.2f} 0) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))',
    f'  (fp_text user "USB" (at 0 {L2 - 2.5:.2f} 0) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))',
    f'  (fp_text user "3V3" (at {-half + 2.6:.2f} {y0:.2f} 0) (layer "F.SilkS") (effects (font (size 0.8 0.8) (thickness 0.12))))',
    f'  (fp_text user "GND" (at {half - 2.6:.2f} {y0:.2f} 0) (layer "F.SilkS") (effects (font (size 0.8 0.8) (thickness 0.12))))',
]
doc = ('(footprint "ESP32-S3_DevKit_Socket" (version 20240108) (generator "hrt_make_footprints")\n'
       '  (layer "F.Cu")\n'
       f'  (descr "Two 1x{DEV_PINS} female sockets for the two-USB-C ESP32-S3-WROOM-1 dev board, rows {DEV_ROW_SPACING} mm apart; '
       'pads on B.Cu only (milled, unplated)")\n'
       '  (attr through_hole)\n' + '\n'.join(texts + lines + pads) + '\n)\n')
open('../kicad/hrt.pretty/ESP32-S3_DevKit_Socket.kicad_mod', 'w').write(doc)
print('wrote ESP32-S3_DevKit_Socket')
