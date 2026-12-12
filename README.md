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
| TRS MIDI out (Type A or B) | Written, builds; GPIO14 and GPIO13, running status. Not yet tried on hardware. |
| BLE MIDI in and out (peripheral) | Written, builds; advertises as "HRT", one central at a time. Not yet tried on hardware. |
| TRS MIDI in (H11L1 opto) | Written, builds; GPIO18. Not yet tried on hardware. |
| Pairing button (GPIO4 + BOOT) and status LED | Written, builds. Not yet tried on hardware. |
| Carrier PCB ([hardware/](hardware/README.md)) | Designed, passes KiCad's checks. Not yet milled. |
| Case ([hardware/case/](hardware/case/README.md)) | First draft in SolidCraft, not printed yet. Pairing button plunger and an optional LED light pipe in. |

## Hardware

The [carrier PCB](hardware/README.md) puts all of the wiring below on one 50 × 70 mm board that the dev board plugs into.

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
| GPIO14 | 22 Ω | TRS **tip** |
| GPIO13 | 22 Ω | TRS **ring** |
| GND | | TRS **sleeve** (MIDI pin 2) |

TRS Type A, the MIDI Association standard, has the data (MIDI pin 5) on the tip and the current source (pin 4) on the ring. Some gear (older Arturia and Novation) uses Type B, which swaps them. With both tip and ring on GPIOs, the firmware sends the data on one and holds the other high, so the **jack type is a setting** (Type A by default) rather than wiring. The two 22 Ω resistors add up to the 43 Ω the MIDI spec asks for at 3.3 V.

The simple wiring also works, for Type A only: GPIO14 through 10 Ω to the tip, 3.3 V through 33 Ω to the ring, and the ring GPIO set to −1.

### TRS MIDI in

MIDI in is optically isolated, as the MIDI spec requires, so the sending gear and HRT never share a ground.

| Part | Notes |
|---|---|
| H11L1 optocoupler (6-pin DIP) | Fast enough for MIDI and happy at 3.3 V. A 6N138 needs extra parts at 3.3 V; a 4N35 is too slow. |
| 220 Ω resistor | Sets the LED current |
| 4 × BAT85 Schottky diode | A bridge in front of the LED, so Type A and Type B both work with no setting. 1N4148s work too, with less margin for gear whose MIDI out runs on 3.3 V. |
| 1 kΩ resistor | Pull-up on the opto's output |
| 100 nF capacitor | Across the opto's supply |
| Second 3.5 mm TRS jack | The MIDI in jack |

| From | Through | To |
|---|---|---|
| TRS **tip** and **ring** | Diode bridge (the two AC corners) | |
| Bridge **+** corner (the two bands) | 220 Ω | H11L1 pin 1 (LED anode) |
| Bridge **−** corner (the two plain ends) | | H11L1 pin 2 (LED cathode) |
| TRS **sleeve** | | Not connected |
| 3.3 V | | H11L1 pin 6 (VCC), with 100 nF to GND |
| GND | | H11L1 pin 5 |
| H11L1 pin 4 (output) | 1 kΩ up to 3.3 V | GPIO18 (UART1 RX) |

Whichever way the current arrives, the bridge steers it through the LED the right way, so MIDI in takes Type A and Type B alike. Wired without the bridge (ring through 220 Ω to pin 1, tip to pin 2, a 1N4148 reversed across the LED), it takes Type A only, and Type B gear stays silent but comes to no harm.

### Pairing button and LED

| From | Through | To |
|---|---|---|
| GPIO4 | Push button (normally open) | GND |
| GPIO48 | | The board's own RGB LED (WS2812); nothing to wire |

The button needs no resistor: HRT turns on the pin's internal pull-up. BOOT does the same job as the button, minus forgetting devices, so a bare board works without one. If the LED stays dark, check the setting below: the DevKitC-1 v1.1 has it on GPIO38, and some clones need an **RGB** solder jumper bridged.

## Layout

| Path | What it is |
|---|---|
| `main/` | The app: `usb_midi_host.c` (USB host class driver, both directions), `trs_midi.c` (UART MIDI in and out), `ble_midi.c` (NimBLE peripheral, both directions, pairing), `panel.c` (pairing button and status LED), `main.c` (queue and router task) |
| `components/midi_core/` | Plain C with no ESP-IDF dependency, tested on the PC: USB-MIDI packets both ways, BLE-MIDI packets both ways, the MIDI byte-stream parser (`midi_parser.c`, used by TRS in and BLE in), running status, and the router (`midi_router.c`: who goes where, SysEx hold) |
| `test/` | Host tests for `midi_core` |
| `hardware/` | The carrier PCB: KiCad project and milling files ([details](hardware/README.md)), and its 3D-printed case ([details](hardware/case/README.md)) |

## Building

| Task | Command |
|---|---|
| Firmware | `. ~/esp/esp-idf/export.sh`, then `idf.py build` (ESP-IDF v6.1; the `espressif/usb` component is fetched on the first build) |
| Flash and watch the log | `idf.py -p /dev/ttyUSB0 flash monitor`, through the UART port |
| Host tests | `make -C test` |
| Settings | `idf.py menuconfig`, menu **HRT** (below) |

| Setting | Default | What it does |
|---|---|---|
| TRS MIDI out: tip GPIO | 14 | The pin wired to the out jack's tip |
| TRS MIDI out: ring GPIO | 13 | The pin wired to the out jack's ring; −1 for the simple wiring (ring on 3.3 V) |
| TRS MIDI out: jack type | Type A | Type B swaps tip and ring, for gear that uses it. Needs the ring GPIO. |
| TRS MIDI in: RX GPIO | 18 | The pin the opto's output drives; −1 turns MIDI in off |
| TRS MIDI out: use running status | on | Leaves out repeated channel status bytes. The MIDI spec requires receivers to handle this; turn it off for one that doesn't. |
| BLE MIDI name | HRT | What computers and phones see. 8 characters at most: it shares the advertisement with the MIDI service ID. |
| Pairing button GPIO | 4 | −1 leaves only BOOT |
| Pairing window, seconds | 60 | How long HRT takes new devices after a press |
| Status LED (WS2812) GPIO | 48 | −1 for none |
| Log every MIDI message | off | Prints each message in hex on the console, for trying a new keyboard. It slows the output down, so leave it off in use. |

## Connecting over Bluetooth

HRT is a BLE MIDI peripheral: the computer or phone connects to it, not the other way round. It pairs without a code ("just works") and remembers paired devices across power cycles, up to 8; pairing a ninth forgets the oldest.

So that the neighbors can't play your keyboard, HRT only takes paired devices once something has been paired. The first device to connect to a new HRT pairs freely. After that:

| To | Do this |
|---|---|
| Pair another device | Press the pairing button (or BOOT): HRT takes new devices for 60 s. Only one device connects at a time, so disconnect the current one first. |
| Forget every paired device | Hold the pairing button for 5 s. HRT then takes any device again, like a new one. Forget HRT on the devices too (in their Bluetooth settings), or they will fail to reconnect. |
| Re-pair a device that forgot HRT | Press the pairing button, then connect it again. |

A device that connects without being paired is dropped after 10 s, so it can't hold the one connection. The log says so.

| LED | Means |
|---|---|
| Fast blue blink | Pairing window open |
| Steady blue | A device is connected |
| Slow blue blink | Nothing paired yet: any device can connect |
| Off | Waiting for a paired device |
| Three red flashes | Paired devices forgotten |

| Central | How |
|---|---|
| macOS | Audio MIDI Setup → Window → Show MIDI Studio → Bluetooth (the Bluetooth icon) → Connect next to HRT |
| iOS / iPadOS | From a MIDI app's Bluetooth MIDI page (GarageBand: settings → Advanced → Bluetooth MIDI Devices). The system Bluetooth settings don't list MIDI devices. |
| Android | A MIDI app that scans for BLE MIDI (e.g. MIDI BLE Connect), then any app sees it |
| Windows 11 | Windows MIDI Services sees paired BLE MIDI devices; pair HRT in Settings → Bluetooth first |
| Synth with a BLE MIDI central (WIDI, etc.) | Usually connects to the first BLE MIDI device it finds |

MIDI the central sends to HRT goes to the TRS jack and to the USB keyboard. Casio's light-up keyboards light keys only for notes on certain channels; see the keyboard's manual.

Once HRT is running as a USB host, the native port no longer shows up as a serial device. On a board with a COM port that doesn't matter; on one without, hold BOOT while resetting to flash.
