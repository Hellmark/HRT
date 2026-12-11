# HRT

**Host, Relay, Transmit.** A small box for the ESP32-S3: plug a USB MIDI keyboard into it, and its MIDI comes out of a 3.5 mm TRS MIDI jack and over Bluetooth LE MIDI. The keyboard needs no computer, and it gets a wireless option.

## Status

| Part | State |
|---|---|
| USB MIDI host (keyboard in) | Written, builds; logs what the keyboard sends. Not yet tried on hardware. |
| TRS MIDI out (Type A) | Planned |
| BLE MIDI out (peripheral) | Planned |

## Hardware

| Part | Notes |
|---|---|
| ESP32-S3 board | The native USB pins (GPIO19 D−, GPIO20 D+) become the USB host port. |
| USB-A socket or USB-C OTG adapter | The keyboard plugs in here. |
| 5 V supply for the keyboard | As host, HRT has to put 5 V on the port's VBUS. On most boards that pin is an input only: check for a jumper that powers the OTG port, or wire 5 V to VBUS on a USB-A breakout. A polyfuse is cheap insurance. |
| Second power or serial port | The native port is busy being the host, so power and logs come in another way: the board's UART USB port, or a USB-serial adapter on UART0. |

### TRS MIDI out (planned wiring)

| From | Through | To |
|---|---|---|
| UART TX GPIO | 10 Ω | MIDI pin 5, TRS **tip** |
| 3.3 V | 33 Ω | MIDI pin 4, TRS **ring** |
| GND | | MIDI pin 2, TRS **sleeve** |

That is TRS Type A, the MIDI Association standard. Some gear (older Arturia and Novation) uses Type B, which swaps tip and ring.

## Layout

| Path | What it is |
|---|---|
| `main/` | The app: `usb_midi_host.c` (USB host class driver) and `main.c` |
| `components/midi_core/` | Plain C with no ESP-IDF dependency (USB-MIDI packet decoding), tested on the PC |
| `test/` | Host tests for `midi_core` |

## Building

| Task | Command |
|---|---|
| Firmware | `. ~/esp/esp-idf/export.sh`, then `idf.py build` (ESP-IDF v6.1; the `espressif/usb` component is fetched on the first build) |
| Flash and watch the log | `idf.py -p /dev/ttyUSB0 flash monitor`, through the UART port |
| Host tests | `make -C test` |

Once HRT is running as a USB host, the native port no longer shows up as a serial device. To flash through it again, hold BOOT while resetting.
