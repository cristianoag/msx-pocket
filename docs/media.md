# BIOS, cartridges and settings

No BIOS or game ROM is included, downloaded or embedded. Provide only files
you own or are legally permitted to use.

## SD layout

```text
msx/
  bios/
    MSX.ROM              # MSX1: 32 KiB
    MSX2.ROM             # MSX2: 32 KiB
    MSX2EXT.ROM          # MSX2: 16 KiB
    MSX2P.ROM            # MSX2+: 32 KiB
    MSX2PEXT.ROM         # MSX2+: 16 KiB
    DISK.ROM             # optional compatible 16 KiB disk BIOS
  roms/
    GAME.ROM             # optional cartridge, up to 2 MiB
```

The menu also offers BIOS folders `expert`, `hotbit`, `fs-a1f`, `fs-a1fx`,
`fs-a1wsx`, and `omega` below `msx/bios/`. The reference core supports
`PANASONIC.ROM` (64 KiB) for the Panasonic profiles and `OMEGA.ROM`
(256 KiB) for Omega. For details on original BIOS layout and importing
reference-compatible images, see the
[supplied reference documentation](https://github.com/cristianoag/esp32_clones/blob/main/software/esp32_s3_msx/README.md).
The touchscreen menu lists ROMs in `msx/roms/`, with paging and an eject
option. File names are shown as stored; use short names for readability.

The reference core supports cartridge, disk and tape media internally; this
initial board UI exposes **one cartridge slot**, with automatic mapper
detection. The disk/tape APIs are present in the reference core but are not
exposed by this touchscreen UI. Do not assume the optional `DISK.ROM` alone
provides a touchscreen disk browser.

The machine menu offers MSX1, MSX2 and MSX2+ with 64/128/512 KiB defaults;
RAM can be changed to 64/128/256/512 KiB. The selected BIOS directory,
machine, RAM and cartridge are stored in NVS. The firmware defaults to NTSC
and 60 Hz; PAL selection is not exposed by this touchscreen UI.
