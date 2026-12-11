"""Writes ../kicad/HRT.kicad_sch (and the project symbol library) from design.py.
Adapted from The_SynthNES's generator: every pin gets a short wire and a net
label (or a power symbol), so the schematic and the PCB share one netlist."""
import uuid, math
from sexpr import parse, dump, find, unq, libsym, pins
from design import COMP, DEV_PIN_NAMES, DEV_PINS, GPIO_PAIR, GPIO_RX, GPIO_RING, GPIO_TIP

def U(): return str(uuid.uuid4())
ROOT = U()
F = '(effects (font (size 1.27 1.27)))'
FH = '(effects (font (size 1.27 1.27)) hide)'

# ------------------------------------------------------------ project symbol library
def pin_s(typ, x, y, rot, name, num, length=5.08):
    return (f'(pin {typ} line (at {x:.2f} {y:.2f} {rot}) (length {length}) (name "{name}" {F}) (number "{num}" {F}))')

def dev_type(n):
    nm = DEV_PIN_NAMES[n]
    if nm == 'GND': return 'power_in'
    if nm == '3V3': return 'power_out' if n == 1 else 'passive'   # one driver per net
    if nm.startswith('IO') or nm in ('TX', 'RX'): return 'bidirectional'
    return 'passive'

top = (DEV_PINS - 1) * 2.54 / 2
dev_pins = [pin_s(dev_type(n), -15.24, top - (n - 1) * 2.54, 0, DEV_PIN_NAMES[n], n) for n in range(1, DEV_PINS + 1)]
dev_pins += [pin_s(dev_type(n), 15.24, top - (n - DEV_PINS - 1) * 2.54, 180, DEV_PIN_NAMES[n], n)
             for n in range(DEV_PINS + 1, 2 * DEV_PINS + 1)]

def symdef(name, ref, value, fp, ds, rect, pinlist, refy, valy):
    return (f'(symbol "{name}" (pin_names (offset 1.016)) (in_bom yes) (on_board yes)'
            f' (property "Reference" "{ref}" (at 0 {refy} 0) {F}) (property "Value" "{value}" (at 0 {valy} 0) {F})'
            f' (property "Footprint" "{fp}" (at 0 0 0) {FH}) (property "Datasheet" "{ds}" (at 0 0 0) {FH})'
            f' (symbol "{name}_0_1" (rectangle (start {rect[0]} {rect[1]}) (end {rect[2]} {rect[3]}) (stroke (width 0.254) (type default)) (fill (type background))))'
            f' (symbol "{name}_1_1" {" ".join(pinlist)}))')

h = top + 2.54
LOCAL = {
 'ESP32-S3_DevKit': symdef('ESP32-S3_DevKit', 'U', 'ESP32-S3 N16R8 dev board', 'hrt:ESP32-S3_DevKit_Socket', '',
                           (-10.16, h, 10.16, -h), dev_pins, h + 2.54, -h - 2.54),
}
open('../kicad/hrt.kicad_sym', 'w').write('(kicad_symbol_lib (version 20220914) (generator kicad_symbol_editor)\n  '
                                          + '\n  '.join(LOCAL.values()) + '\n)\n')

def get_sym(lib_id):
    lib, name = lib_id.split(':')
    if lib == 'hrt': return parse(LOCAL[name])[0]
    return libsym(lib, name)

# ------------------------------------------------------------ placement (mm, A4 landscape, y down)
POS = {
 'U1': (220.98, 101.6),
 'J1': (30.48, 63.5), 'D1': (63.5, 50.8), 'D2': (63.5, 68.58), 'D3': (83.82, 50.8), 'D4': (83.82, 68.58),
 'R1': (104.14, 50.8), 'U2': (134.62, 63.5), 'R2': (162.56, 50.8), 'C1': (162.56, 76.2),
 'J2': (30.48, 139.7), 'R3': (63.5, 134.62), 'R4': (63.5, 149.86),
 'SW1': (124.46, 139.7), 'J3': (124.46, 162.56),
 'H1': (172.72, 177.8), 'H2': (185.42, 177.8), 'H3': (198.12, 177.8),
}
STUB = 2.54
POWER_SYMS = {'GND': 'power:GND', '+3V3': 'power:+3V3'}
out = []
used = {}
pwr_n = [0]

def add_symbol(lib_id, ref, value, fp, x, y, pinnums, rot=0):
    sym = get_sym(lib_id); used[lib_id] = sym
    props = []
    for p in find(sym, 'property'):
        key = unq(p[1]); at = find(p, 'at')[0]
        if key.startswith('ki_') or key == 'Description': continue
        val = {'Reference': ref, 'Value': value, 'Footprint': fp}.get(key, unq(p[2]))
        eff = find(p, 'effects'); eff = dump(eff[0]) if eff else F
        props.append(f'(property "{key}" "{val}" (at {x + float(at[1]):.2f} {y - float(at[2]):.2f} {at[3] if len(at) > 3 else 0}) {eff})')
    pin_s_ = ' '.join(f'(pin "{n}" (uuid {U()}))' for n in pinnums)
    bom = 'no' if lib_id == 'Mechanical:MountingHole' else 'yes'
    out.append(f'(symbol (lib_id "{lib_id}") (at {x:.2f} {y:.2f} {rot}) (unit 1) (in_bom {bom}) (on_board yes) (dnp no)'
               f' (uuid {U()}) {" ".join(props)} {pin_s_}'
               f' (instances (project "HRT" (path "/{ROOT}" (reference "{ref}") (unit 1)))))')

ROT = {'GND': {(1, 0): 90, (-1, 0): 270, (0, -1): 180, (0, 1): 0},
       '+3V3': {(1, 0): 270, (-1, 0): 90, (0, -1): 0, (0, 1): 180}}
def add_power(net, x, y, o=None):
    pwr_n[0] += 1
    rot = ROT[net][o] if (o and net in ROT) else 0
    add_symbol(POWER_SYMS.get(net, 'power:PWR_FLAG'), f'#PWR{pwr_n[0]:02d}', net if net in POWER_SYMS else 'PWR_FLAG',
               '', x, y, ['1'], rot)

def wire(x1, y1, x2, y2):
    out.append(f'(wire (pts (xy {x1:.2f} {y1:.2f}) (xy {x2:.2f} {y2:.2f})) (stroke (width 0) (type default)) (uuid {U()}))')

def label(net, x, y, ox, oy):
    ang = {(1, 0): 0, (-1, 0): 180, (0, -1): 90, (0, 1): 270}[(ox, oy)]
    just = 'left bottom' if ang in (0, 90) else 'right bottom'
    # global labels: their net names carry no sheet prefix, so they match the PCB's
    out.append(f'(global_label "{net}" (shape passive) (at {x:.2f} {y:.2f} {ang}) (fields_autoplaced yes)'
               f' (effects (font (size 1.27 1.27)) (justify {"left" if ang in (0, 90) else "right"})) (uuid {U()})'
               f' (property "Intersheetrefs" "${{INTERSHEET_REFS}}" (at {x:.2f} {y:.2f} 0) {FH}))')

def noconnect(x, y): out.append(f'(no_connect (at {x:.2f} {y:.2f}) (uuid {U()}))')

for ref, (lib_id, value, fp, pinmap, _) in COMP.items():
    if lib_id is None: continue
    x, y = POS[ref]
    sym = get_sym(lib_id); pl = pins(sym)
    add_symbol(lib_id, ref, value, fp, x, y, [p['num'] for p in pl])
    for p in pl:
        px, py = x + p['x'], y - p['y']
        r = math.radians(p['rot']); ox, oy = round(-math.cos(r)), round(math.sin(r))
        net = pinmap.get(p['num']) or (pinmap.get(int(p['num'])) if p['num'].isdigit() else None)
        if not net:
            if p['type'] != 'no_connect': noconnect(px, py)
            continue
        ex, ey = px + ox * STUB, py + oy * STUB
        wire(px, py, ex, ey)
        if net in POWER_SYMS:
            add_power(net, ex, ey, (ox, oy))
        else:
            label(net, ex, ey, ox, oy)

# GND has only power inputs: mark it as driven
fx, fy = 172.72, 160.02
add_power('PWR_FLAG', fx, fy); wire(fx, fy, fx, fy + 5.08); add_power('GND', fx, fy + 5.08)

notes = [
 (20.32, 30.48, 'MIDI IN: the BAT85 bridge feeds the H11L1 LED the right way round from a Type A or a Type B jack. Sleeve left open (MIDI spec).'),
 (20.32, 34.29, f'H11L1 output: pulled up to 3V3, read on GPIO{GPIO_RX} (UART1 RX).'),
 (20.32, 113.03, f'MIDI OUT: tip on GPIO{GPIO_TIP}, ring on GPIO{GPIO_RING}, each through 22R (43R total, as the MIDI spec asks at 3.3V).'),
 (20.32, 116.84, 'The firmware sends on one and holds the other high: tip sends for Type A, ring for Type B (menuconfig).'),
 (20.32, 120.65, 'Sleeve to GND.'),
 (101.6, 119.38, f'Pairing button on GPIO{GPIO_PAIR} (internal pull-up). J3: a panel button in parallel.'),
 (172.72, 30.48, 'Dev board in two 1x22 sockets. Milled board: pads on the bottom only, GND plane on top,'),
 (172.72, 34.29, 'four wire vias join GND between the layers. No copper under the antenna.'),
]
for (x, y, t) in notes:
    out.append(f'(text "{t}" (at {x} {y} 0) (effects (font (size 1.27 1.27)) (justify left bottom)) (uuid {U()}))')

libs = []
for lib_id, sym in used.items():
    s = list(sym); s[1] = f'"{lib_id}"'
    libs.append(dump(s))
doc = (f'(kicad_sch (version 20230121) (generator eeschema) (uuid {ROOT}) (paper "A4")\n'
       f'  (title_block (title "HRT carrier: ESP32-S3 dev board + TRS MIDI in/out + pairing button") (date "2026-12-11") (rev "1")'
       f' (comment 1 "50 x 70 mm, milled double-sided, all through-hole"))\n'
       f'  (lib_symbols\n    ' + '\n    '.join(libs) + '\n  )\n  '
       + '\n  '.join(out) +
       f'\n  (sheet_instances (path "/" (page "1")))\n)\n')
open('../kicad/HRT.kicad_sch', 'w').write(doc)
print('symbols placed:', sum(1 for o in out if o.startswith('(symbol')))
