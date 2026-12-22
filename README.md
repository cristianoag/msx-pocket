# MSX Pocket

An ESP32-S3 MSX emulator for the **ESP32-4848S040 / Guition-style 4-inch
480x480 capacitive touch panel**. The emulator here is based on the fMSX 6.0
ESP32 port from [ESP32 Clone Series](https://github.com/cristianoag/esp32_clones/tree/main/software/esp32_s3_msx).
This repository adds a board-specific RGB/touch interface and a Bluetooth LE
keyboard host with on-screen pairing, reconnect and unpair controls.

> The board is the [AliExpress 480x480 ESP32-S3 panel](https://www.aliexpress.com/item/1005008797813823.html).
> It is **not** the Waveshare 4-inch board or the VIEWE 480x480 board; their
> GPIO maps differ. The connected USB bridge is a CH340, not native ESP32 USB.

## 3D-printable case

A case styled after the Gradiente MBW-12 monitor, with USB-C and microSD on the
right. These are renders; the case has not been test printed yet. See the
[print and assembly guide](hardware/case/README.md).

| Front | Rear |
| --- | --- |
| ![Front view of the case](hardware/case/preview/front.png) | ![Rear view of the case](hardware/case/preview/rear.png) |

![Exploded view of the case](hardware/case/preview/exploded.png)

An optional [Gradiente Expert stand](hardware/case/README.md#expert-stand), with
no electronics, holds the monitor.

![Gradiente Expert stand with the monitor and keyboard](hardware/case/preview/expert.png)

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
RGB output, GT911 touch, SD card media and Bluetooth LE HID input. The onboard
optional audio output is disabled by default because its pins overlap the
relay outputs; see [hardware](docs/hardware.md). The project does not add USB
keyboard support: this board's USB-C data is connected to CH340, and GPIO19/20
are already used for touch and LCD. The ESP32-S3 supports BLE, not Bluetooth
Classic; USB-dongle-only or Classic-only keyboards are not supported.

Physical pairing, touch and display validation must be done on the connected
board; compilation and host tests alone cannot verify these peripherals.
