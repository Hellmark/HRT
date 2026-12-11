# HRT

**Host, Relay, Transmit.** A small box for the ESP32-S3: plug a USB MIDI keyboard into it, and its MIDI comes out of a 3.5 mm TRS MIDI jack and over Bluetooth LE MIDI. The keyboard needs no computer, and it gets a wireless option. MIDI also goes the other way: a phone or computer can play the keyboard over Bluetooth, which lights the keys on keyboards like the Casio LK-160.

## Routing

| From ↓ / To → | TRS out | BLE out | USB keyboard |
|---|---|---|---|
| USB keyboard | ✓ | ✓ | |
| BLE in | ✓ | | ✓ |
| TRS in | | ✓ | ✓ |

Nothing goes back out where it came in, so HRT can't make a MIDI loop by itself; there is deliberately no TRS thru, since a keyboard plugged into both TRS jacks would hear itself. While one source is partway through a SysEx message, the others' messages wait until it ends.

## Status

| Part | State |
|---|---|
| USB MIDI host (keyboard in and out) | Written, builds. Not yet tried on hardware. |
| TRS MIDI out (Type A) | Written, builds; GPIO17, running status. Not yet tried on hardware. |
| BLE MIDI in and out (peripheral) | Written, builds; advertises as "HRT", one central at a time. Not yet tried on hardware. |
| TRS MIDI in (H11L1 opto) | Written, builds; GPIO18. Not yet tried on hardware. |
| Pairing button (GPIO4 + BOOT) | Planned |

## Hardware

| Part | Notes |
|---|---|
| ESP32-S3 board | The native USB pins (GPIO19 D−, GPIO20 D+) become the USB host port. |
| USB-A socket or USB-C OTG adapter | The keyboard plugs in here. |
| 5 V supply for the keyboard | As host, HRT has to put 5 V on the port's VBUS. On most boards that pin is an input only: check for a jumper that powers the OTG port, or wire 5 V to VBUS on a USB-A breakout. A polyfuse is cheap insurance. |
| Second power or serial port | The native port is busy being the host, so power and logs come in another way: the board's UART USB port, or a USB-serial adapter on UART0. |
| Cable to the keyboard | A USB-C to USB-B cable, or a USB-C to USB-A OTG adapter plus the keyboard's usual cable. Avoid docks and media hubs, especially ones with power pass-through: they can push 5 V back into the board. |

### Power

HRT runs from the **left USB-C port** (COM): a USB charger, a power bank or a computer. That 5 V also feeds the keyboard through the bridged USB-OTG pads, so a bus-powered keyboard takes its current from the same supply; a keyboard with its own power supply, like the LK-160, takes almost none. HRT itself draws roughly 100–150 mA with Bluetooth on. Some power banks switch off when the load is that small. In a box, 5 V can come in on the **5Vin** pin instead.

### Tested board

A two-USB-C ESP32-S3-WROOM-1 N16R8 board (DevKitC-1 style). Seen from the front with the ports at the top:

| Port or pad | Use |
|---|---|
| Left USB-C (COM, next to the USB-serial chip) | Power, flashing and the log |
| Right USB-C (native USB) | The keyboard, through an OTG adapter or C-to-C cable |
| **USB-OTG** pads on the back | Bridge them so the board powers the keyboard. After that, never plug a computer into the right port. |

GPIO35–37 belong to the octal PSRAM on N16R8 boards, so don't use them.

### TRS MIDI out

| From | Through | To |
|---|---|---|
| GPIO17 (UART1 TX) | 10 Ω | MIDI pin 5, TRS **tip** |
| 3.3 V | 33 Ω | MIDI pin 4, TRS **ring** |
| GND | | MIDI pin 2, TRS **sleeve** |

That is TRS Type A, the MIDI Association standard. Some gear (older Arturia and Novation) uses Type B, which swaps tip and ring.

### TRS MIDI in

MIDI in is optically isolated, as the MIDI spec requires, so the sending gear and HRT never share a ground.

| Part | Notes |
|---|---|
| H11L1 optocoupler (6-pin DIP) | Fast enough for MIDI and happy at 3.3 V. A 6N138 needs extra parts at 3.3 V; a 4N35 is too slow. |
| 220 Ω resistor | Sets the LED current |
| 1N4148 diode | Protects the LED if the jack is wired backwards |
| 1 kΩ resistor | Pull-up on the opto's output |
| 100 nF capacitor | Across the opto's supply |
| Second 3.5 mm TRS jack | The MIDI in jack |

| From | Through | To |
|---|---|---|
| TRS **ring** (MIDI pin 4) | 220 Ω | H11L1 pin 1 (LED anode) |
| TRS **tip** (MIDI pin 5) | | H11L1 pin 2 (LED cathode) |
| H11L1 pin 2 | 1N4148, band toward pin 1 | H11L1 pin 1 |
| TRS **sleeve** | | Not connected |
| 3.3 V | | H11L1 pin 6 (VCC), with 100 nF to GND |
| GND | | H11L1 pin 5 |
| H11L1 pin 4 (output) | 1 kΩ up to 3.3 V | GPIO18 (UART1 RX) |

The jack is Type A, like the output. If gear plugged in sends nothing, it may be Type B: swap tip and ring, or use a Type A–B adapter cable. A backwards jack does no harm; it just stays silent.

## Layout

| Path | What it is |
|---|---|
| `main/` | The app: `usb_midi_host.c` (USB host class driver, both directions), `trs_midi.c` (UART MIDI in and out), `ble_midi.c` (NimBLE peripheral, both directions), `main.c` (queue and router task) |
| `components/midi_core/` | Plain C with no ESP-IDF dependency, tested on the PC: USB-MIDI packets both ways, BLE-MIDI packets both ways, the MIDI byte-stream parser (`midi_parser.c`, used by TRS in and BLE in), running status, and the router (`midi_router.c`: who goes where, SysEx hold) |
| `test/` | Host tests for `midi_core` |

## Building

| Task | Command |
|---|---|
| Firmware | `. ~/esp/esp-idf/export.sh`, then `idf.py build` (ESP-IDF v6.1; the `espressif/usb` component is fetched on the first build) |
| Flash and watch the log | `idf.py -p /dev/ttyUSB0 flash monitor`, through the UART port |
| Host tests | `make -C test` |
| Settings | `idf.py menuconfig`, menu **HRT** (below) |

| Setting | Default | What it does |
|---|---|---|
| TRS MIDI out: TX GPIO | 17 | The pin that drives the jack's tip |
| TRS MIDI in: RX GPIO | 18 | The pin the opto's output drives; −1 turns MIDI in off |
| TRS MIDI out: use running status | on | Leaves out repeated channel status bytes. The MIDI spec requires receivers to handle this; turn it off for one that doesn't. |
| BLE MIDI name | HRT | What computers and phones see. 8 characters at most: it shares the advertisement with the MIDI service ID. |
| Log every MIDI message | off | Prints each message in hex on the console, for trying a new keyboard. It slows the output down, so leave it off in use. |

## Connecting over Bluetooth

HRT is a BLE MIDI peripheral: the computer or phone connects to it, not the other way round. It pairs without a code ("just works") and remembers bonds across power cycles.

| Central | How |
|---|---|
| macOS | Audio MIDI Setup → Window → Show MIDI Studio → Bluetooth (the Bluetooth icon) → Connect next to HRT |
| iOS / iPadOS | From a MIDI app's Bluetooth MIDI page (GarageBand: settings → Advanced → Bluetooth MIDI Devices). The system Bluetooth settings don't list MIDI devices. |
| Android | A MIDI app that scans for BLE MIDI (e.g. MIDI BLE Connect), then any app sees it |
| Windows 11 | Windows MIDI Services sees paired BLE MIDI devices; pair HRT in Settings → Bluetooth first |
| Synth with a BLE MIDI central (WIDI, etc.) | Usually connects to the first BLE MIDI device it finds |

MIDI the central sends to HRT goes to the TRS jack and to the USB keyboard. Casio's light-up keyboards light keys only for notes on certain channels; see the keyboard's manual.

Once HRT is running as a USB host, the native port no longer shows up as a serial device. On a board with a COM port that doesn't matter; on one without, hold BOOT while resetting to flash.
