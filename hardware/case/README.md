# HRT case

A two-part 3D-printed case for the [carrier board](../README.md), held together by four screws from below. The two at the board's back corners (H1 and H2) do two jobs: they go up through the base, the board and into pillars in the lid, so they clamp the board and close the case. The middle hole (H3) holds the board down, and one more screw at the front right holds the front of the lid. A tongue and groove lines the halves up. Outside size: 60.6 × 74.6 × 29.6 mm.

![The closed case](case.png)

| Base | Lid, from below |
|---|---|
| ![The base](case_base.png) | ![The lid from below](case_lid.png) |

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
| 1 | Run a steel M3 screw into the H2 pillar in the lid (back right, next to the antenna) once and take it out again, to cut the thread for the nylon screw | |
| 2 | Put the carrier board in the base. Screw the middle hole (H3) from below, nut on top of the board, before the dev board goes in. | 1 × M3 × 12 countersunk, 1 × M3 nut |
| 3 | Plug in the dev board, put the lid on, and screw it on from below: the two back corners through the board into the lid's pillars, and the front right corner | 3 × M3 × 20 countersunk, self-tapping into the plastic; **nylon** at the back right (H2) |

The H2 pillar is 5.4 mm wide, thinner than the others, to clear the antenna.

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
| `ext_r` | 6 mm | Extra room on the right for the front lid screw |
| `lip_h`, `fit` | 1.5, 0.15 mm | Tongue height and its gap in the groove |

## Not in yet

| What | Why it matters |
|---|---|
| Pairing button | SW1 and BOOT are both inside. The board's J3 header is there for a panel button in the lid. |
| Status LED | The RGB LED is on the dev board, under the lid: needs a hole or a light pipe. |
