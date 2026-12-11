# Single source of truth for the HRT carrier's schematic and PCB.
# Board: 50 x 70 mm, portrait, y down. Dev board on the right with its USB
# ports at the bottom edge; MIDI parts in the strip on the left; both TRS
# jacks on the left edge, near the bottom corner.
#
# Milled, double-sided, unplated: every part is soldered on the bottom, so
# every pad is on B.Cu only. The top is one GND plane; vias are wires pushed
# through and soldered on both sides.

BOARD_W, BOARD_H = 50.0, 70.0

# Dev board (from its datasheet; row spacing and pin position ASSUMED)
DEV_W, DEV_L, DEV_ANT, DEV_PINS = 28.0, 57.0, 6.0, 22
DEV_ROW_SPACING = 25.4
DEV_X = BOARD_W - 2.0 - DEV_ROW_SPACING / 2      # J2 row 2 mm in from the right edge
DEV_Y = BOARD_H - 0.5 - DEV_L / 2                 # USB end 0.5 mm in from the bottom edge

# Milling rules
TRACK_W, CLEARANCE = 0.6, 0.4
PAD_D = 2.0                     # every pad at least this
PAD_DRILL_HDR = 1.0
VIA_D, VIA_DRILL = 2.0, 0.8     # a wire through, soldered both sides
EDGE_CLEAR = 0.6
HOLE_CLEAR = 0.6                # copper on the plane side keeps this far from any hole

# Antenna: no copper on either layer, no tracks, no vias (x0, y0, x1, y1)
ANT_TOP = DEV_Y - DEV_L / 2     # dev board PCB's top edge
KEEPOUT = (18.0, 0.0, BOARD_W, ANT_TOP + 0.5)

# Dev board pins (J1 = pads 1-22, J2 = pads 23-44), per the board's schematic
J1_NAMES = ['3V3', '3V3', 'RST', 'IO4', 'IO5', 'IO6', 'IO7', 'IO15', 'IO16', 'IO17', 'IO18', 'IO8',
            'IO3', 'IO46', 'IO9', 'IO10', 'IO11', 'IO12', 'IO13', 'IO14', '5VIN', 'GND']
J2_NAMES = ['GND', 'TX', 'RX', 'IO1', 'IO2', 'IO42', 'IO41', 'IO40', 'IO39', 'IO38', 'IO37', 'IO36',
            'IO35', 'IO0', 'IO45', 'IO48', 'IO47', 'IO21', 'IO20', 'IO19', 'GND', 'GND']
DEV_PIN_NAMES = {i + 1: n for i, n in enumerate(J1_NAMES)}
DEV_PIN_NAMES.update({i + 23: n for i, n in enumerate(J2_NAMES)})
def dev_pin(name, row=J1_NAMES):
    return row.index(name) + 1

# GPIOs (match the firmware's defaults)
GPIO_PAIR, GPIO_RX, GPIO_RING, GPIO_TIP = 4, 18, 13, 14

FP_R = 'Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P2.54mm_Vertical'
FP_D = 'Diode_THT:D_DO-34_SOD68_P2.54mm_Vertical_AnodeUp'
FP_JACK = 'hrt:Jack_3.5mm_PJ-307_5pin'

# ref: (symbol, value, footprint, {pad: net}, placement)
# placement: ('at', x, y, rot) footprint origin, or ('pads', pad1 xy, pad2 xy)
COMP = {
 'U1': ('hrt:ESP32-S3_DevKit', 'ESP32-S3 N16R8 dev board', 'hrt:ESP32-S3_DevKit_Socket',
        {dev_pin('3V3'): '+3V3', 2: '+3V3', dev_pin(f'IO{GPIO_PAIR}'): 'PAIR_BTN', dev_pin(f'IO{GPIO_RX}'): 'MIDI_RX',
         dev_pin(f'IO{GPIO_RING}'): 'RING_IO', dev_pin(f'IO{GPIO_TIP}'): 'TIP_IO', dev_pin('GND'): 'GND'},
        ('at', DEV_X, DEV_Y, 0)),
 # MIDI in: diode bridge -> 220R -> H11L1 LED; output pulled up to 3V3, to GPIO18
 'J1': ('Connector_Audio:AudioJack3_SwitchTR', 'MIDI IN', FP_JACK, {'T': 'IN_T', 'R': 'IN_R'}, ('at', 2.0, 49.0, 270)),
 'D1': ('Device:D_Schottky', 'BAT85', FP_D, {1: 'LED_P', 2: 'IN_T'}, ('pads', (10.0, 25.0), (10.0, 27.54))),
 'D2': ('Device:D_Schottky', 'BAT85', FP_D, {1: 'LED_P', 2: 'IN_R'}, ('pads', (4.0, 25.0), (4.0, 27.54))),
 'D3': ('Device:D_Schottky', 'BAT85', FP_D, {1: 'IN_T', 2: 'LED_N'}, ('pads', (10.04, 39.6), (7.5, 39.6))),
 'D4': ('Device:D_Schottky', 'BAT85', FP_D, {1: 'IN_R', 2: 'LED_N'}, ('pads', (1.92, 33.54), (4.46, 33.54))),
 'R1': ('Device:R', '220', FP_R, {1: 'LED_P', 2: 'LED_A'}, ('pads', (7.0, 25.0), (7.0, 27.54))),
 'U2': ('Isolator:H11L1', 'H11L1', 'Package_DIP:DIP-6_W7.62mm_Socket',
        {1: 'LED_A', 2: 'LED_N', 4: 'MIDI_RX', 5: 'GND', 6: '+3V3'}, ('at', 7.0, 31.0, 0)),
 'R2': ('Device:R', '1k', FP_R, {1: '+3V3', 2: 'MIDI_RX'}, ('pads', (19.0, 36.06), (19.0, 38.6))),
 'C1': ('Device:C', '100nF', 'Capacitor_THT:C_Disc_D3.0mm_W1.6mm_P2.50mm', {1: '+3V3', 2: 'GND'},
        ('pads', (17.5, 31.0), (17.5, 33.5))),
 # MIDI out: tip and ring each on a GPIO through 22R (firmware picks Type A/B)
 'J2': ('Connector_Audio:AudioJack3_SwitchTR', 'MIDI OUT', FP_JACK, {'T': 'OUT_T', 'R': 'OUT_R', 'S': 'GND'},
        ('at', 2.0, 63.0, 270)),
 'R3': ('Device:R', '22', FP_R, {1: 'TIP_IO', 2: 'OUT_T'}, ('pads', (17.0, 63.5), (17.0, 66.04))),
 'R4': ('Device:R', '22', FP_R, {1: 'RING_IO', 2: 'OUT_R'}, ('pads', (17.0, 59.0), (17.0, 56.46))),
 # Pairing button, plus a header for a panel button wired in parallel
 'SW1': ('Switch:SW_Push', 'PAIR', 'Button_Switch_THT:SW_PUSH_6mm', {1: 'PAIR_BTN', 2: 'GND'}, ('at', 3.5, 15.0, 0)),
 'J3': ('Connector_Generic:Conn_01x02', 'PANEL BTN', 'Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical',
        {1: 'PAIR_BTN', 2: 'GND'}, ('at', 14.0, 15.0, 0)),
 'H1': ('Mechanical:MountingHole', 'M3', 'MountingHole:MountingHole_3.2mm_M3', {}, ('at', 4.0, 4.0, 0)),
 'H2': ('Mechanical:MountingHole', 'M3 nylon', 'MountingHole:MountingHole_3.2mm_M3', {}, ('at', 46.0, 4.0, 0)),
 'H3': ('Mechanical:MountingHole', 'M3', 'MountingHole:MountingHole_3.2mm_M3', {}, ('at', DEV_X, DEV_Y, 0)),
}

# Route order: the tight MIDI-in bridge first, then the rest.
ROUTE_ORDER = ['LED_A', 'LED_P', 'LED_N', 'IN_R', 'IN_T', 'MIDI_RX', 'OUT_R', 'OUT_T', 'RING_IO', 'TIP_IO',
               'PAIR_BTN', '+3V3']
