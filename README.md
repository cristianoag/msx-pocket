# MSX Pocket

The MSX Pocket project is an ESP32-S3 MSX emulator for the **ESP32-4848S040 / Guition-style 4-inch
480x480 capacitive touch panel**, in the spirit of the Gradiente Expert.

This is an adaptation of the MSX firmware from the
[ESP32 Clones project](https://github.com/cristianoag/esp32_clones/tree/main/software/esp32_s3_msx)
to use a new screen. It replaces the
video output with the square touch panel, and adds a Bluetooth LE keyboard host
with on-screen pairing, reconnect and unpair controls.

![Render of the Gradiente Expert stand with the monitor and keyboard](hardware/case/preview/expert.png)


> **This is a DIY hobby project and is not to be sold.** Build it for yourself,
> for fun and to keep the MSX alive. It is not affiliated with or endorsed by
> Gradiente. 

## The Gradiente Expert

The Expert XP-800 was Gradiente's MSX home computer and one of the two MSX
machines made for the Brazilian market, along with Epcom's Hotbit. It was shown
at the Informática '85 fair in São Paulo and reached the shops on 1 December
1985, a week after the Hotbit and in time for Christmas.

Based on the National CF-3000, it looked more like a piece of stereo equipment
than a computer, with a detached keyboard and two cartridge slots on the front.
Inside was the usual MSX1 hardware: a Z80A at 3.58 MHz, a TMS9918-family video
chip, AY-3-8910 sound and 64 KiB of RAM.

The GPC-1 followed in 1987, then the black Expert Plus and DD Plus in 1989, the
latter with a built-in 3.5-inch floppy drive. Brazilian users hoped for an MSX2
Expert that never came, and Gradiente ended its MSX line in 1990. Source:
[Gradiente Expert on Wikipedia](https://en.wikipedia.org/wiki/Gradiente_Expert).

## BOM (bill of materials)

| Qty | Part | Link |
| --- | --- | --- |
| 1 | ESP32-S3 4-inch 480x480 capacitive touch board (ESP32-4848S040) | [AliExpress](https://s.click.aliexpress.com/e/_c4pL25P8) |
| 1 | 8 Ω 2 W mini speaker with 1.25 mm 2-pin plug, for sound (sold in packs of 2 or 4) | [AliExpress](https://s.click.aliexpress.com/e/_c4XmQ3GQ) |

Plug the speaker into the board's speaker socket (P7), not the battery socket
(P6), which uses the same connector. The screws for the case are listed in the
[case notes](hardware/case/README.md).

## 3D-printable case

A case styled after the Gradiente MBW-12 monitor, with USB-C and microSD on the
right. 

| Front | Rear |
| --- | --- |
| ![Front view of the case](hardware/case/preview/front.png) | ![Rear view of the case](hardware/case/preview/rear.png) |

![Exploded view of the case](hardware/case/preview/exploded.png)

An optional [Gradiente Expert stand](hardware/case/README.md#expert-stand), with
no electronics, holds the monitor (shown at the top of this page).

## Quick start

1. Install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html) and Python 3.
2. From this repository, run:

   ```powershell
   python software/tools/dependencies.py
   pio run -d software
   pio run -d software -t upload --upload-port COM3
   pio device monitor -p COM3 -b 115200
   ```

   Replace `COM3` with your serial port. The first build downloads the pinned
   reference core (internet access required) and the two pinned libraries.
   The firmware binary is `software/.pio/build/esp32-4848s040/firmware.bin`.
3. Format a microSD card as FAT32. Copy your legally obtained BIOS into
   `msx/bios/` on the card; the default machine is MSX1 and needs `MSX.ROM`
   (32 KiB). Put optional cartridge ROMs anywhere on the card (`msx/roms/` is
   the browser's default) and pick one under **Cartridge**. Insert the card
   before power-on (or tap the SD status row to retry after inserting it). If
   the card is not detected after a reset or flash, unplug and replug USB.
   **No BIOS or games are bundled.**
4. On the screen choose **Bluetooth keyboard > Scan for keyboards**. Put your
   keyboard in Bluetooth pairing mode, disconnect it from your PC/phone if it
   reconnects there, then tap its name. The scan also lists unnamed BLE
   devices; use **More keyboards** to page through results. A saved keyboard reconnects at boot;
   **Forget / unpair keyboard** removes it. See [Bluetooth pairing](docs/bluetooth.md).
5. The MSX boots on its own at power-on. Touch anywhere (or press F12) to open
   the menu; after 5 seconds without a touch or key press it closes and the MSX
   screen returns. The menu stays up only when the MSX cannot boot, for example
   when the BIOS files are missing, and its bottom line says why.
   The screen works without a keyboard, including pairing and file selection.

## Documentation

- [Build, flash and troubleshooting](docs/build.md)
- [Hardware and pin mapping](docs/hardware.md)
- [3D-printable MBW-12 style case](hardware/case/README.md)
- [Bluetooth keyboard pairing and controls](docs/bluetooth.md)
- [BIOS, cartridges and machine settings](docs/media.md)
- [Architecture and reference attribution](docs/architecture.md)

## Scope and status

MSX1, MSX2 and MSX2+ use the reference fMSX core. The board adapter provides
RGB output, GT911 touch, SD card media and Bluetooth LE HID input. Sound plays
through the board's amplifier once a speaker is connected; its pins are shared
with the relay outputs, so read [hardware](docs/hardware.md#audio-and-relays)
before flashing a board with relays. The project does not add USB
keyboard support: this board's USB-C data is connected to CH340, and GPIO19/20
are already used for touch and LCD. The ESP32-S3 supports BLE, not Bluetooth
Classic; USB-dongle-only or Classic-only keyboards are not supported.

Physical pairing, touch and display validation must be done on the connected
board; compilation and host tests alone cannot verify these peripherals.
