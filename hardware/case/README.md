# HRT case

A 3D-printed case in two halves, with a button and a light pipe, for the [carrier board](../README.md), held together by four screws from below. The two at the board's back corners (H1 and H2) do two jobs: they go up through the base, the board and into pillars in the lid, so they clamp the board and close the case. The middle hole (H3) holds the board down, and one more screw at the front right holds the front of the lid. A tongue and groove lines the halves up. Outside size: 60.6 × 74.6 × 29.6 mm, and 31.6 mm to the top of the button.

![The closed case](case.png)

| Base | Lid, from below |
|---|---|
| ![The base](case_base.png) | ![The lid from below](case_lid.png) |

**First draft, not printed yet.**

## USB opening

![The USB opening from the front](case_usb.png)

One opening in the lid's front, shaped as two rounded slots, one centered on each USB-C port. The port positions come from the dev board's assembly drawing, which puts them 11.96 mm apart. Each slot is 12.6 × 7 mm with 2.5 mm corners. They overlap by 0.64 mm, so the opening is 24.56 mm wide overall, with a 1.3 mm notch at the top marking the middle and no wall between the ports. The bottom edge runs straight across, so it prints as a clean bridge and never leaves a loose tip of lid where the opening dips into the base. A plug's plastic body has to pass into the wall for the plug to seat, so the slots are sized for the body, not the metal plug. Any two plugs that fit the bare board side by side also fit the case. A 0.5 mm chamfer around the outside edge guides a plug in.

The slots can't be made narrower than `usb_pitch + 0.3 mm`. Any narrower and they would come apart, leaving a sliver of wall between the ports too thin to print. SolidCraft refuses such a value.

## Dev board height

The dev board's height sets the USB opening, the light pipe's length and the case's height. It comes from one parameter, `sock_h`:

| `sock_h` | Mounting | Case height | Screws (H1, H2, front) |
|---|---|---|---|
| 8.5 mm (default) | Standard 2.54 mm female header sockets | 29.6 mm | M3 × 20 |
| 5 mm | Low-profile sockets | 26.1 mm | M3 × 20 |
| 0 | Soldered straight into the carrier | 21.6 mm | M3 × 16 |

The dev board's underside sits at `sock_h + pin_spacer` (the 2.5 mm plastic spacer on its pins) above the carrier. The room under the lid's ceiling is whichever needs more: the dev board with its tallest part (5.4 mm), or the carrier's tallest part (10 mm, the upright resistors), plus 1 mm either way. So soldered, the ceiling stops at 11 mm, set by the resistors. The screw pilots in the lid get shorter when there is less room, so they never break through the top. When the USB opening reaches below the seam, which happens soldered, it is cut into the base as well. A plug on J3 needs about 17 mm of headroom, which only the sockets give; with the button plunger in the lid, J3 is not needed.

## Pairing button

A printed plunger presses SW1 through the lid. Its 6 mm cap comes up through a hole in the top, an 8 mm flange under the lid's ceiling stops it falling out, and a 4 mm stem reaches down to the switch. The flange rides in a short guide under the ceiling, so the long stem can't tip. Nothing holds the plunger up, so it rests on the switch:

| SW1's height | Cap above the lid |
|---|---|
| 5 mm (designed for) | 1.7 mm |
| 4.3 mm | 1.0 mm |
| Over 5.3 mm | Switch held down: set `sw_h` to the switch's height and export again |

## Status LED light pipe

A 3 mm rod, printed in clear or natural filament, carries the dev board's RGB LED up through the lid. Its 5 mm head sits in a 1 mm counterbore in the lid's top and stands 0.5 mm out with a rounded edge; the rod is a snug fit in its 3.1 mm hole and ends 0.5 mm above the LED. It stays thin because a tall round part, likely a capacitor, stands about 2.2 mm to the LED's left. The LED's position comes from the dev board's assembly drawing: 12.1 mm right of the 3V3 pin row and 36.9 mm down from pin 1.

The light pipe is optional, for a case printed in clear filament that needs no hole:

| Way | How |
|---|---|
| Parameter | `led_pipe`: 1 for the light pipe, 0 for none. Only 0 and 1 are allowed. |
| Configuration | The rows **Light pipe** and **Clear case** set it |
| Ready-made | `HRT_case_lid_no_pipe.stl` is the lid with no hole |

At 0 the lid's counterbore and hole and the light pipe body are suppressed, and the lid is exactly the one without them.

## Files

| File | What it is |
|---|---|
| `HRT_case.sc` | The SolidCraft design. Every size is a parameter (table below). |
| `HRT_case.step` | Both halves, the button and the light pipe, for other CAD programs |
| `HRT_case_base.stl`, `HRT_case_lid.stl`, `HRT_case_button.stl` | For printing |
| `HRT_case_light_pipe.stl` | The light pipe, for printing in clear or natural filament |
| `HRT_case_lid_no_pipe.stl` | The lid with no light pipe hole, for a clear case |

## Printing

| Part | How |
|---|---|
| Base | As it comes, floor on the bed |
| Lid | Upside down, top on the bed. The USB opening's lower edge becomes a 24.6 mm straight bridge. |
| Button | Upside down, cap on the bed. The flange overhangs the cap by 1 mm. |
| Light pipe | Head on the bed, in clear or natural filament. 100% infill carries the light best. |

None of the parts needs supports.

## Assembly

| Step | What | Hardware |
|---|---|---|
| 1 | Run a steel M3 screw into the H2 pillar in the lid (back right, next to the antenna) once and take it out again, to cut the thread for the nylon screw | |
| 2 | Put the carrier board in the base. Screw the middle hole (H3) from below, nut on top of the board, before the dev board goes in. | 1 × M3 × 12 countersunk, 1 × M3 nut |
| 3 | Drop the button into its hole from inside the lid, stem first through the guide. Push the light pipe into its hole from the top until the head sits in its counterbore. |  |
| 4 | Plug in the dev board, put the lid on, and screw it on from below: the two back corners through the board into the lid's pillars, and the front right corner | 3 × M3 × 20 countersunk (M3 × 16 with the dev board soldered in; see "Dev board height"), self-tapping into the plastic; **nylon** at the back right (H2) |

The H2 pillar is 5.4 mm wide, thinner than the others, to clear the antenna.

## Check before printing

These sizes are estimates from the board drawing, not measured on the real parts:

| What | Assumed | Parameter |
|---|---|---|
| The jacks' front collar | 6.4 mm hole, centered 2.5 mm above the board's top | `jack_d`, `jack_z` |
| The sockets' height | 8.5 mm standard female headers, with the dev board's 2.5 mm pin spacer on top, so its underside is 11 mm up | `sock_h`, `pin_spacer` |
| The USB-C ports' height | Centered 1.6 mm above the dev board's top (half a 3.2 mm port) | `usb_z` follows |
| The USB plug bodies | Up to 12.6 × 7 mm each | `usb_slot_w`, `usb_h` |
| Room under the board | 5 mm for solder joints and trimmed leads | `under` |
| The tallest parts | 5.4 mm on the dev board (the round part beside the LED), 10 mm on the carrier (upright resistors) | `devb_parts_h`, `parts_h` |
| SW1's height | 5 mm from the board to the top of the plunger (common 6 mm tact switches are 4.3 or 5 mm) | `sw_h` |
| The LED's height | 1 mm tall on the dev board | `led_top` follows |
| The light pipe's fit | 3.1 mm hole for the 3 mm rod; too loose, glue it or lower `pipe_fit` | `pipe_fit` |

## Parameters

| Name | Value | Meaning |
|---|---|---|
| `bw`, `bl` | 50, 70 mm | The board's size |
| `clr` | 0.3 mm | Gap between the board and the walls |
| `wall`, `floor_t`, `top_t` | 2 mm | Wall, floor and top thickness |
| `ext_r` | 6 mm | Extra room on the right for the front lid screw |
| `lip_h`, `fit` | 1.5, 0.15 mm | Tongue height and its gap in the groove |
| `usb_c`, `usb_pitch` | 35.25, 11.96 mm | Midpoint between the two USB-C ports, and how far apart they are |
| `sock_h` | 8.5 mm | Female header sockets' height; 0 for the dev board soldered straight into the carrier |
| `pin_spacer`, `devb_t` | 2.5, 1.6 mm | The plastic spacer on the dev board's pins, and the dev board's thickness |
| `devb_parts_h`, `parts_h` | 5.4, 10 mm | The tallest part on the dev board and on the carrier |
| `top_gap` | 19 mm, follows | Room from the board's top to the lid's ceiling: `max(sock_h + pin_spacer + devb_t + devb_parts_h, parts_h) + 1 mm` |
| `usb_z` | 14.2 mm, follows | Height of the ports' centers above the board's top: `sock_h + pin_spacer + devb_t + 1.6 mm` |
| `usb_slot_w`, `usb_h`, `usb_r` | 12.6, 7, 2.5 mm | Each port's slot: width (at least `usb_pitch + 0.3 mm`), height and corner radius (under `usb_h/2`) |
| `btn_x`, `btn_y` | 6.75, 52.75 mm | SW1's center |
| `sw_h`, `sw_gap` | 5, 0.3 mm | SW1's height, and the slack left above it for a switch a little taller |
| `btn_d`, `btn_out` | 6, 2 mm | The cap's diameter, and how far it would stand out of the lid with the flange against the ceiling |
| `fl_d`, `fl_t` | 8, 2 mm | The flange's diameter and thickness |
| `stem_d` | 4 mm | The stem's diameter |
| `guide_l` | 4 mm | How far the guide hangs below the ceiling |
| `btn_clr` | 0.2 mm | Gap around the cap and the flange, and around the light pipe's head |
| `led_pipe` | 1 | 1: light pipe; 0: none, for a clear case |
| `led_x`, `led_y` | 34.71, 18.76 mm | The RGB LED's center |
| `led_top`, `led_gap` | 13.6 mm (follows: `sock_h + pin_spacer + devb_t + 1 mm`), 0.5 mm | The LED's top above the board, and the gap between it and the pipe |
| `pipe_d`, `pipe_fit` | 3, 0.1 mm | The rod's diameter, and how much bigger its hole is |
| `pipe_head_d`, `pipe_head_t` | 5, 1.5 mm | The head's diameter and thickness (1 mm of it sits in the counterbore) |

