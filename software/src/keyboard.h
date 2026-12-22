#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace pocket {
struct KeyState {
  uint8_t matrix[16];
  uint8_t modifiers = 0;
  uint8_t menu = 0;
  uint8_t previous[6] = {};

  KeyState() { memset(matrix, 0xff, sizeof(matrix)); }
  void clear() { memset(matrix, 0xff, sizeof(matrix)); memset(previous, 0, sizeof(previous)); modifiers = menu = 0; }
  void press(unsigned row, unsigned bit) { if (row < 16 && bit < 8) matrix[row] &= static_cast<uint8_t>(~(1u << bit)); }
  void key(uint8_t code) {
    if (code >= 4 && code <= 29) { unsigned n = 22 + code - 4; press(n / 8, n % 8); return; }
    if (code >= 30 && code <= 38) { unsigned n = code - 29; press(n / 8, n % 8); return; }
    if (code >= 58 && code <= 67) { unsigned n = code - 58; if (n >= 5) { press(6, 0); n -= 5; } press(6, 5 + n); return; }
    switch (code) {
      case 39: press(0, 0); break; case 40: case 88: press(7, 7); break;
      case 41: press(7, 2); break; case 42: press(7, 5); break; case 43: press(7, 3); break;
      case 44: press(8, 0); break; case 45: press(1, 2); break; case 46: press(1, 3); break;
      case 47: press(1, 5); break; case 48: press(1, 6); break; case 49: case 50: press(1, 4); break;
      case 51: press(1, 7); break; case 52: press(2, 0); break; case 53: press(2, 1); break;
      case 54: press(2, 2); break; case 55: press(2, 3); break; case 56: press(2, 4); break;
      case 57: press(6, 3); break; case 68: press(7, 6); break; case 72: press(7, 4); break;
      case 73: press(8, 2); break; case 74: press(8, 1); break; case 76: press(8, 3); break;
      case 79: press(8, 7); break; case 80: press(8, 4); break; case 81: press(8, 6); break;
      case 82: press(8, 5); break; case 84: press(9, 2); break; case 85: press(9, 0); break;
      case 86: press(10, 5); break; case 87: press(9, 1); break;
      case 89: case 90: case 91: case 92: press(9, 4 + code - 89); break;
      case 93: case 94: case 95: case 96: case 97: press(10, code - 93); break;
      case 98: press(9, 3); break; case 99: press(10, 7); break; case 100: press(2, 5); break;
      case 133: press(10, 6); break;
      default: break;
    }
  }
  bool report(const uint8_t* data, size_t size) {
    if (size < 8 || !data) return false;
    for (unsigned i = 2; i < 8; ++i) if (data[i] == 1) return false;
    memset(matrix, 0xff, sizeof(matrix));
    modifiers = data[0];
    if (modifiers & 0x22) press(6, 0);
    if (modifiers & 0x11) press(6, 1);
    if (modifiers & 0x04) press(6, 2);
    if (modifiers & 0x40) press(6, 4);
    for (unsigned i = 2; i < 8; ++i) {
      const uint8_t code = data[i];
      if (code == 0 || code == 2 || code == 3) continue;
      key(code);
      bool old = false;
      for (uint8_t value : previous) if (value == code) old = true;
      if (!old && (code == 69 || code == 40 || code == 41 || code == 42 || code == 75 || code == 78 ||
                   (code >= 30 && code <= 39) || (code >= 89 && code <= 98) ||
                   (code >= 79 && code <= 82))) menu = code;
    }
    memcpy(previous, data + 2, 6);
    return true;
  }
  uint8_t takeMenu() { uint8_t value = menu; menu = 0; return value; }
};

inline bool isKeyboardName(const char* name) {
  if (!name) return false;
  for (const char* p = name; *p; ++p) {
    if ((p[0] == 'k' || p[0] == 'K') && (p[1] == 'e' || p[1] == 'E') &&
        (p[2] == 'y' || p[2] == 'Y') && (p[3] == 'b' || p[3] == 'B')) return true;
  }
  return false;
}

inline bool keyboardReport(const uint8_t* data, size_t size) {
  return data && (size == 8 || (size == 9 && data[0] == 1));
}

inline const uint8_t* reportBytes(const uint8_t* data, size_t size) {
  return size == 9 && data[0] == 1 ? data + 1 : data;
}

inline unsigned videoScale(int x, int width) {
  return static_cast<unsigned>(x) * static_cast<unsigned>(width) / 256;
}
}
