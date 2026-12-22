# Hardware

## Target

- [Product listing supplied by the user](https://www.aliexpress.com/item/1005008797813823.html)
- [Community pinout and wiring verification](https://github.com/Figment-Sieve-Industries/esp32-4848s040-lab/blob/main/docs/02-pinout.md)
- [Community ESP32-4848S040 BSP pin map](https://github.com/andrzejroszkowski/esp-bsp-86box/blob/main/pinmap.md)
- ESP32-S3-N16R8 (16 MB flash, 8 MB octal PSRAM), 480x480 RGB IPS, ST7701S
  controller, GT911 capacitive touch, CH340C USB-to-UART bridge.
- The firmware uses the Arduino_GFX 1.5.9 `st7701_type9` sequence for the
  GUITION 86-box 480x480 panel, 8 MHz pixel clock and a single PSRAM framebuffer.
- The menu is redrawn only when its title, status, rows or selection change.
  RGB cache writes are batched per update rather than flushing every glyph;
  this avoids clearing a static menu twice per second and flickering on the
  single-framebuffer panel.

| Signal | GPIO | Notes |
| --- | --- | --- |
| LCD DE / VSYNC / HSYNC / PCLK | 18 / 17 / 16 / 21 | RGB565 |
| Red R0-R4 | 11, 12, 13, 14, 0 | GPIO0 is also BOOT |
| Green G0-G5 | 8, 20, 3, 46, 9, 10 | GPIO20 is not native USB here |
| Blue B0-B4 | 4, 5, 6, 7, 15 | |
| LCD SPI CS / SCK / MOSI | 39 / 48 / 47 | 9-bit ST7701 init; SCK/MOSI shared with SD |
| Backlight | 38 | Active high |
| Touch SDA / SCL | 19 / 45 | GT911; firmware probes 0x5D then 0x14; no reset/interrupt GPIO |
| microSD CS / SCK / MOSI / MISO | 42 / 48 / 47 / 41 | SPI mode, not SDMMC; mounted at 1 MHz after display init (4 MHz reads failed on the tested board) |
| UART TX / RX | 43 / 44 | CH340 USB-C; serial 115200 |
| Audio I2S BCLK / LRCLK / DATA | 1 / 2 / 40 | Also relay 3 / relay 2 / relay 1; see below |

The board's LCD and touch resets are shared RC power-on resets, not ESP32
GPIOs. Native USB pins GPIO19/20 are used by the panel/touch and USB-C is
connected only to the CH340; firmware therefore uses BLE for keyboards.

## Audio and relays

Audio is **on by default** and the choice made in the menu is saved. Output is
22050 Hz mono I2S, copied to both channels, into the on-board NS4168 amplifier.
To hear it:

- The three 0 Ω links must be on R21-R23. Vendor boards can ship with them on
  R25-R27 for relays; see the
  [vendor note](https://github.com/guitionofficial/ESP32-series/blob/master/4.0inch_ESP32-4848S040/4.0inch_ESP32-4848S040/1-Demo/Operating%20instructions/Operating%20instructions.txt).
- Connect a small 4 or 8 Ω speaker to the board's speaker connector.

GPIO1/2/40 are shared with the relay outputs. **On a board with relays, keep
audio off and nothing connected to the relay terminals** before flashing: the
audio signals would switch the relays. The firmware does not control relays.

The I2S master clock must stay unassigned (`I2S_PIN_NO_CHANGE`). Its default of
GPIO0 is the panel's most significant red line and corrupts the picture.

## Flash and serial

Use the board's USB-C port. Windows commonly enumerates the CH340 as COM3;
the port can change. If flashing fails, hold BOOT (GPIO0), press RESET, then
release BOOT after download starts. Do not use `--upload-port COM5/6` if
those are Bluetooth RFCOMM ports from an unrelated device.
