# MSX Pocket firmware

Ready-to-flash firmware for the ESP32-4848S040 board (ESP32-S3, 16 MB flash,
8 MB PSRAM). You do not need to build anything.

| File | Flash address | Use it for |
| --- | --- | --- |
| [msx-pocket-full.bin](msx-pocket-full.bin) | `0x0` | First install. Replaces whatever is on the board and clears saved settings and the paired keyboard. |
| [msx-pocket-update.bin](msx-pocket-update.bin) | `0x10000` | Updating a board that already runs MSX Pocket. Keeps settings and the paired keyboard. |

Built on 22 December 2026. SHA-256:

```text
f2988be3b1da4b8ecbc6c19680b2c5846be6454ed9c81c0b6e9a70f62b26579c  msx-pocket-full.bin
ca8b4203bc89e889b5563ebd56299dc62c8850a30874ce611048fbb848bbd389  msx-pocket-update.bin
```

## Before you start

- Connect the board with a USB **data** cable. It appears as a CH340 serial
  port, such as `COM3` on Windows. If no port appears, install the
  [CH340 driver](https://www.wch-ic.com/downloads/CH341SER_EXE.html).
- Close any serial monitor that is using the port.

## Option 1: from the browser

1. Open [ESP Tool](https://espressif.github.io/esptool-js/) in Chrome or Edge on
   a computer.
2. Under **Program**, choose a baud rate of 921600, click **Connect** and pick
   the board's port.
3. Set the flash address to `0x0`, choose `msx-pocket-full.bin` and click
   **Program**. For an update, use `0x10000` and `msx-pocket-update.bin`.
4. Do not tick or press **Erase all** for an update.

## Option 2: from the command line

With Python 3 installed, from the repository root:

```powershell
pip install esptool
```

First install:

```powershell
python -m esptool --chip esp32s3 --port COM3 --baud 921600 write_flash 0x0 firmware\msx-pocket-full.bin
```

Update:

```powershell
python -m esptool --chip esp32s3 --port COM3 --baud 921600 write_flash 0x10000 firmware\msx-pocket-update.bin
```

Replace `COM3` with your port (`/dev/ttyUSB0` on Linux, with `/` in the file
path). If the transfer fails, use `--baud 115200`.

## After flashing

1. Put your BIOS in `msx/bios/` on a FAT32 microSD card, as described in
   [BIOS and cartridges](../docs/media.md). No BIOS or games are included.
2. Insert the card, then **unplug and replug USB**. The card is often not
   detected straight after flashing.
3. Pair a [Bluetooth keyboard](../docs/bluetooth.md) from the on-screen menu.

## Terms

This firmware is for **non-commercial use only**; do not sell it or devices
loaded with it. It contains [fMSX](https://fms.komkon.org/fMSX/) by Marat
Fayzullin and a mapper database under CC BY-NC-SA 4.0. See
[attribution](../docs/architecture.md) for these and the other components.

## Refreshing these files

After changing the code, build and recreate both files. `boot_app0.bin` comes
from the PlatformIO packages folder.

```powershell
pio run -d software
$build = "software\.pio\build\esp32-4848s040"
python -m esptool --chip esp32s3 merge_bin -o firmware\msx-pocket-full.bin `
  --flash_mode dio --flash_freq 80m --flash_size 16MB `
  0x0 $build\bootloader.bin 0x8000 $build\partitions.bin `
  0xe000 $HOME\.platformio\packages\framework-arduinoespressif32\tools\partitions\boot_app0.bin `
  0x10000 $build\firmware.bin
Copy-Item $build\firmware.bin firmware\msx-pocket-update.bin
Get-FileHash firmware\*.bin
```

Then update the date and checksums above.
