# Bluetooth keyboard

## Pairing

1. Power the board. The MSX boots; touch the screen to open the menu.
2. Select **Bluetooth keyboard** and then **Scan for keyboards**. Scanning
   takes 15 seconds and shows up to 32 connectable BLE devices. HID and
   keyboard-named devices are listed first. Use **More keyboards / next page**
   to see additional results.
3. Put the keyboard into its Bluetooth **pairing mode**. Disconnect/unpair it
   from your PC or phone if it automatically reconnects there.
4. Tap the keyboard name. The display shows connecting, pairing and ready
   statuses. It accepts standard BLE advertisements, shortened names and
   devices that do not advertise the HID service (`0x1812`). Other named
   devices may appear too; after connecting, the emulator verifies HID
   support and reports an error if it is absent.
5. If the keyboard displays a numeric PIN, enter it on the touchscreen using
   the digit row and **Submit PIN**, or use a previously connected keyboard.
   If the board and keyboard both display a PIN, compare them and select
   **Yes, PIN matches** only when identical.
6. Once connected, the address and name are stored in NVS; future boots attempt
   to reconnect automatically. Use **Reconnect saved keyboard** to retry
   manually. The address is also saved after secure pairing, even if the
   keyboard ends the link to finish pairing; the board retries automatically.
   **Forget / unpair keyboard** removes the saved device and bond.

## Keyboard behavior

- BLE HID boot keyboard reports (8 bytes) and report-ID-prefixed reports
  (ID 1 followed by 8 bytes) are supported. The host subscribes to every
  notifying input report (`2A4D`) and to the boot keyboard report (`2A22`).
  It requests boot protocol when the boot report exists and report protocol
  otherwise.
- Keyboards send keystrokes only over an encrypted link, so the board encrypts
  every connection, including reconnects of a bonded keyboard, before
  subscribing.
- F12 opens the menu; Up/Down, Enter and Escape navigate it. The menu closes
  after 5 seconds without a touch or key press, except during a Bluetooth scan
  or PIN entry. Reopening it during a game returns to the same page.
- Shift, Ctrl, Graph (left Alt), Code (right Alt), letters, digits, function
  keys and arrows map to the MSX matrix. F6-F10 map to Shift+F1-F5. F11 maps
  to MSX Select. Caps Lock and keypad keys are also mapped.
- The board supports Bluetooth **Low Energy** only. Bluetooth Classic
  keyboards and USB-dongle-only keyboards are not supported. Some BLE
  keyboards use a proprietary service instead of standard HID; those are not
  supported. The current interface has no text-entry/keyboard auto-detection
  for proprietary layouts.
- The displayed Bluetooth status and serial `Bluetooth:` messages distinguish
  scan, connection, service/subscription and pairing failures. The board keeps
  trying to reach the saved keyboard; after a reboot or keyboard sleep, press
  a key to wake it.
- Serial diagnostics (115200 baud): `bt scan`, `bt devices`,
  `bt connect <number>` (1-based from `bt devices`), `bt status` and
  `bt forget`.
  Every discoverable device is logged with its name, address and signal
  strength, including devices whose names arrive in a scan response.
- If the keyboard is currently connected to Windows or an iPhone, switch off
  Bluetooth on those devices or use the keyboard's dedicated pairing shortcut
  to make it discoverable by the board. A keyboard already connected to
  another host may stop advertising entirely.
