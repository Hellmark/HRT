# HRT

**Host, Relay, Transmit.** A small box for the ESP32-S3: plug a USB MIDI keyboard into it, and its MIDI comes out of a 3.5 mm TRS MIDI jack and over Bluetooth LE MIDI. The keyboard needs no computer, and it gets a wireless option.

## Status

| Part | State |
|---|---|
| USB MIDI host (keyboard in) | Written, builds. Not yet tried on hardware. |
| TRS MIDI out (Type A) | Written, builds; GPIO17, running status. Not yet tried on hardware. |
| BLE MIDI out (peripheral) | Planned |

## Hardware

| Part | Notes |
|---|---|
| ESP32-S3 board | The native USB pins (GPIO19 D−, GPIO20 D+) become the USB host port. |
| USB-A socket or USB-C OTG adapter | The keyboard plugs in here. |
| 5 V supply for the keyboard | As host, HRT has to put 5 V on the port's VBUS. On most boards that pin is an input only: check for a jumper that powers the OTG port, or wire 5 V to VBUS on a USB-A breakout. A polyfuse is cheap insurance. |
| Second power or serial port | The native port is busy being the host, so power and logs come in another way: the board's UART USB port, or a USB-serial adapter on UART0. |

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

## Layout

| Path | What it is |
|---|---|
| `main/` | The app: `usb_midi_host.c` (USB host class driver), `trs_out.c` (UART MIDI out), `main.c` (queue and router task) |
| `components/midi_core/` | Plain C with no ESP-IDF dependency (USB-MIDI packet decoding, running status), tested on the PC |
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
| TRS MIDI out: use running status | on | Leaves out repeated channel status bytes. The MIDI spec requires receivers to handle this; turn it off for one that doesn't. |
| Log every MIDI message | off | Prints each message in hex on the console, for trying a new keyboard. It slows the output down, so leave it off in use. |

Once HRT is running as a USB host, the native port no longer shows up as a serial device. On a board with a COM port that doesn't matter; on one without, hold BOOT while resetting to flash.
