# HRT case

A two-part 3D-printed case for the [carrier board](../README.md). The board screws into the base, and the lid fits over it with a tongue and groove and two screws from below. Outside size: 62.6 × 74.6 × 29.6 mm.

![The closed case](case.png)

**First draft, not printed yet.** The pairing button and the status LED are still inside the case (see "Not in yet").

## Files

| File | What it is |
|---|---|
| `HRT_case.sc` | The SolidCraft design. Every size is a parameter (table below). |
| `HRT_case.step` | Both halves, for other CAD programs |
| `HRT_case_base.stl`, `HRT_case_lid.stl` | For printing |

## Printing

| Part | How |
|---|---|
| Base | As it comes, floor on the bed |
| Lid | Upside down, top on the bed. The USB window is a 23 mm bridge. |

Neither part needs supports.

## Assembly

| Step | What | Hardware |
|---|---|---|
| 1 | Push a nut into each of the three hex traps under the base | 3 × M3 nut; **nylon** for the back right one, which is next to the antenna |
| 2 | Put the carrier board on the standoffs and screw it down from the top. Do the middle hole before the dev board goes in. | 3 × M3 × 8; **nylon** at the back right |
| 3 | Put the lid on and screw it on from below through the two holes in the right-hand corners | 2 × M3 × 16, self-tapping into the plastic |

## Check before printing

These sizes are estimates from the board drawing, not measured on the real parts:

| What | Assumed | Parameter |
|---|---|---|
| The jacks' front collar | 6.4 mm hole, centered 2.5 mm above the board's top | `jack_d`, `jack_z` |
| The USB-C ports' height | Window centered 14.2 mm above the board's top (the dev board sits 11 mm up on its sockets, with the ports on top of it) | `usb_z` |
| The USB plug bodies | One 23 × 7 mm window for both plugs | `usb_w`, `usb_h` |
| Room under the board | 5 mm for solder joints and trimmed leads | `under` |
| Room over the board | 19 mm from the board's top to the lid's ceiling | `top_gap` |

## Parameters

| Name | Value | Meaning |
|---|---|---|
| `bw`, `bl` | 50, 70 mm | The board's size |
| `clr` | 0.3 mm | Gap between the board and the walls |
| `wall`, `floor_t`, `top_t` | 2 mm | Wall, floor and top thickness |
| `ext_r` | 8 mm | Extra room on the right for the lid screws |
| `lip_h`, `fit` | 1.5, 0.15 mm | Tongue height and its gap in the groove |
| `nut_af`, `nut_d` | 5.8, 2.5 mm | Nut trap size across flats, and depth |

## Not in yet

| What | Why it matters |
|---|---|
| Pairing button | SW1 and BOOT are both inside. The board's J3 header is there for a panel button in the lid. |
| Status LED | The RGB LED is on the dev board, under the lid: needs a hole or a light pipe. |
