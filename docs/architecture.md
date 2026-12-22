# Architecture and attribution

## Reference

The supplied [ESP32-S3 MSX reference](https://github.com/cristianoag/esp32_clones/tree/main/software/esp32_s3_msx)
is used for the fMSX core, Z80, VDP, sound and reference ESP32 integration.
The downloader selects only the core and the six small API/audio/mapper
bridge files, pinned to commit `697b91f081fcffe3754046883292fe05f94863b7`.
It verifies Git blob hashes before using them. No VGA, native USB keyboard,
reference menu, or other reference frontend is copied.

**fMSX 6.0 by Marat Fayzullin:** [official project](https://fms.komkon.org/fMSX/).
The upstream terms permit non-profit use with credit; commercial use needs
a separate license. The fetched core retains its original notices. The
reference port contains ESP32 adaptations, mapper data and documentation;
the downloader also retains the reference README and mapper license. The
MSX/BIOS/game ROMs are not part of this repository.

## Board adapter

- `src/main.cpp`: touchscreen menus, machine/media settings, core start/stop
  and platform callback implementation.
- `src/bluetooth.cpp`: BLE central and scan, device selection, GATT HID
  subscription, security, saved-address reconnect and key state.
- `src/keyboard.h`: portable USB HID to MSX physical matrix translation;
  no ESP32 dependency so host tests can exercise edge and modifier behavior.
- `src/display.cpp`: ST7701S initialization and RGB565 frame conversion.
- `src/touch.cpp`: GT911 I2C status/point polling and address fallback.
- `src/storage.cpp`: SPI FAT32 mount, cartridge listing and NVS settings.
- `src/audio.cpp`: optional mono-to-stereo I2S output.

The core runs on Arduino's loop (core 1); BLE and its GATT callbacks run on
core 0. Key state and device lists are mutex protected. The UI and touch
polling stay on the loop/core 1 to avoid sharing the GT911 bus's ISR across
cores. The LCD DMA and core share PSRAM; frame conversion uses a fixed
256-color palette. The picture follows a real MSX on a near-square monitor: it
fills the full 480-pixel width, with a thin strip of the MSX border above and
below (218 of the 240 frame lines stretched to 480; a 192-line picture is about
423 pixels tall). Header and footer belong to the menu. The menu is drawn in the
same framebuffer; the next frame restores the game image after closing it.

## Third-party components

- [Arduino_GFX 1.5.9](https://github.com/moononournation/Arduino_GFX) by
  Moon On Our Nation (MIT), pinned via PlatformIO.
- [NimBLE-Arduino 2.3.4](https://github.com/h2zero/NimBLE-Arduino) by
  Ryan Powell and contributors (Apache 2.0), pinned via PlatformIO.
