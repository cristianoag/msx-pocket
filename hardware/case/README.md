# MSX Pocket monitor case

A small desktop case for the ESP32-4848S040 4-inch panel, styled after the
Gradiente MBW-12 monitor of the Expert MSX. USB-C and microSD are on the right
(seen from the front). Overall size is about 100 x 108 x 59 mm.

> **Not yet test printed.** Board and port dimensions come from listing photos
> and a [community enclosure](https://github.com/artur-safonov/routine-controller-enclosure)
> measured on a real board. Print the coupon first.

![Front](preview/front.png)
![Rear](preview/rear.png)
![Exploded view](preview/exploded.png)

## Parts

| File in `stl/` | Color | Print orientation (as exported) |
| --- | --- | --- |
| `coupon.stl` | any | Right-hand slice of the cabinet, for a fit test |
| `front.stl` | grey | Face down |
| `bezel.stl` | black | Face down; the 2 mm rear lip overhangs, support is optional |
| `panel.stl` | black | Switches up |
| `back.stl` | black | Outer face down, pegs up |
| `hump.stl` | black | Rear face down |

Apart from the optional bezel support, no supports are needed. Suggested
settings: 0.4 mm nozzle, 0.16 mm layers, 3 perimeters, 15% infill. The top
lettering is small; a white paint fill makes it readable.

You also need four M3 x 10 mm socket head cap screws (DIN 912 style, 2.5 mm
hex key), glue, and a little 0.2 mm foam tape for the four rear pegs. The heads
sit just below the back face. The screws cut their own thread into the printed
bosses, so tighten them only until snug. If a screw will not start, run a
2.8 mm drill bit about 10 mm into the hole in `front`; `coupon` has two of the
same holes to try first.

## Fit test

Keep the board in its stock shell (86 x 86 mm), including the rear cover. Print
`coupon.stl`, hold the right side of the board in it with the USB-C port
towards the bottom and the microSD slot towards the top, and check:

- the board sits flat, with its glass 6 mm behind the front face;
- a USB-C cable seats fully;
- the microSD card goes in and out;
- the small hole lines up with the battery button.

If not, change `board`, `board_t`, `usb_up`, `button_up`, `tf_up` or
`port_depth` at the top of [msx-pocket-case.scad](msx-pocket-case.scad).

## Assembly

1. Glue `panel` into the pocket at the bottom of `front`.
2. Lay `front` face down and drop in `bezel`.
3. Lay the board on the bezel, ports to the right as seen from the front.
4. Glue `hump` into the groove of `back`.
5. Put foam on the pegs, close the case and drive in the four screws.

The hump is hollow and opens onto the back of the board, leaving room for a
battery or speaker. Neither is modelled or held in place.

## Screen orientation

This board position is set by the port side. The firmware draws at rotation 0,
which has not been checked against it. If the picture is sideways or upside
down, the display and touch coordinates need rotating in the firmware.

## Expert stand

A mock Gradiente Expert XP-800 that carries the monitor, with no electronics.
It is scaled to the monitor: the computer is 125 x 95 x 29 mm and the separate
keyboard is 136 x 55 x 10 mm. The monitor drops into a shallow seat on top.

![Expert with monitor and keyboard](preview/expert.png)
![Exploded view of the Expert](preview/expert-exploded.png)

| File in `stl/` | Color | Print orientation (as exported) |
| --- | --- | --- |
| `expert-base.stl` | black | Floor down |
| `expert-shell.stl` | grey | Upright, open top and bottom |
| `expert-fascia.stl` | black | Engravings up; thin, so remove it gently |
| `expert-top.stl` | grey | Monitor seat up |
| `expert-keyboard.stl` | grey, then paint | Flat on its bottom |

No supports, screws or electronics are needed. To assemble, glue the shell onto
the lip of the base, the fascia into the front pocket (the cartridge doors pass
through its two windows) and the top onto the shell.

- Glue some coins or washers inside the base first if you want more weight.
- The monitor is not fixed. If it rocks when you tap the screen, put removable
  putty or double-sided tape in the seat.
- Paint the keyboard: black key wells, light grey keys, red STOP and MSX badge,
  green L GRA and R GRA (beside the space bar), and blue cursor keys. Paint the
  A strip on the fascia blue and the B strip teal.

The model is [msx-pocket-expert.scad](msx-pocket-expert.scad). Keep it next to
the monitor model, which it uses for the previews.

## Exporting

Open the `.scad` file in [OpenSCAD](https://openscad.org/downloads.html) (a
recent development snapshot is much faster), choose `part`, render and export.
From a terminal in this folder:

```powershell
openscad -D 'part="front"' -o stl\front.stl msx-pocket-case.scad
```

The `brand` and `model` settings change the lettering. The Gradiente name is
used only to reference the original monitor; this is a non-commercial fan
design with no affiliation.
