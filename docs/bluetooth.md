# Bluetooth keyboard

## Pairing

1. Power the board and wait for the touch menu.
2. Select **Bluetooth keyboard** and then **Scan for keyboards**. Scanning
   takes eight seconds and shows up to 12 HID/BLE keyboard candidates.
3. Put the keyboard into its Bluetooth **pairing mode**. Disconnect/unpair it
   from your PC or phone if it automatically reconnects there.
4. Tap the keyboard name. The display shows connecting, pairing and ready
   statuses. BLE devices must advertise the HID service (`0x1812`) or have
   `keyb` in their name to be offered in the list.
5. If the keyboard displays a numeric PIN, enter it on the touchscreen using
   the digit row and **Submit PIN**, or use a previously connected keyboard.
   If the board and keyboard both display a PIN, compare them and select
   **Yes, PIN matches** only when identical.
6. Once connected, the address and name are stored in NVS; future boots attempt
   to reconnect automatically. Use **Reconnect saved keyboard** to retry
   manually. **Forget / unpair keyboard** removes the saved device and bond.

## Keyboard behavior

- BLE HID boot keyboard reports (8 bytes) and report-ID-prefixed reports
  (ID 1 followed by 8 bytes) are supported. The host subscribes to the HID
  keyboard input report (`2A4D`) and, when available, the general report
  (`2A22`); it requests report protocol when supported.
- F12 opens the menu; Up/Down, Enter and Escape navigate it.
- Shift, Ctrl, Graph (left Alt), Code (right Alt), letters, digits, function
  keys and arrows map to the MSX matrix. F6-F10 map to Shift+F1-F5. F11 maps
  to MSX Select. Caps Lock and keypad keys are also mapped.
- The board supports Bluetooth **Low Energy** only. Bluetooth Classic
  keyboards and USB-dongle-only keyboards are not supported. Some BLE
  keyboards use a proprietary service instead of standard HID; those are not
  supported. The current interface has no text-entry/keyboard auto-detection
  for proprietary layouts.
- The displayed Bluetooth status and serial `Bluetooth:` messages distinguish
  scan, connection, service/subscription and pairing failures. A failed
  connection retries for about two minutes, then waits for a manual action.
