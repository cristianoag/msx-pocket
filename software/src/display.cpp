#include "pocket.h"
#include "menu.h"
#include <Arduino.h>
#include <Arduino_GFX.h>
#include <databus/Arduino_SWSPI.h>
#include <databus/Arduino_ESP32RGBPanel.h>
#include <display/Arduino_RGB_Display.h>
#include <esp_heap_caps.h>
#include <stdio.h>

namespace {
Arduino_SWSPI bus(GFX_NOT_DEFINED, 39, 48, 47, GFX_NOT_DEFINED);
Arduino_ESP32RGBPanel panel(18, 17, 16, 21, 11, 12, 13, 14, 0, 8, 20, 3, 46, 9, 10,
                             4, 5, 6, 7, 15, 1, 10, 8, 50, 1, 10, 8, 20,
                             0, 8000000L, false, 0, 0, 0);
Arduino_RGB_Display gfx(480, 480, &panel, 0, false, &bus, GFX_NOT_DEFINED,
                        st7701_type9_init_operations, sizeof(st7701_type9_init_operations));
uint16_t converted[256];
uint16_t rows[480];
uint16_t colors[256];
uint32_t oldPalette[256];
bool paletteReady = false;
pocket::MenuSnapshot menuSnapshot;
constexpr uint16_t ink = RGB565(240, 244, 250), dim = RGB565(140, 160, 184);
constexpr uint16_t blue = RGB565(38, 105, 240), dark = RGB565(15, 23, 39);

void text(int x, int y, const char* value, uint16_t color, int scale = 2) {
  gfx.setTextSize(scale); gfx.setTextColor(color); gfx.setCursor(x, y); gfx.print(value);
}
void rect(int x, int y, int w, int h, uint16_t color) { gfx.fillRect(x, y, w, h, color); }
void label(int x, int y, const char* value, bool active) {
  rect(x, y, 432, 38, active ? blue : RGB565(25, 38, 60));
  text(x + 10, y + 11, value, ink);
}
}

namespace pocket {
bool displayBegin() {
  pinMode(38, OUTPUT);
  digitalWrite(38, LOW);
  if (!gfx.begin()) { Serial.println("Display: ST7701/RGB initialization failed"); return false; }
  gfx.setTextWrap(false);
  digitalWrite(38, HIGH);
  displayClear();
  return true;
}

void displayClear() { gfx.fillScreen(dark); gfx.flush(true); paletteReady = false; menuSnapshot.clear(); }

void displayText(const char* title, const char* const* lines, unsigned count) {
  menuSnapshot.clear();
  gfx.fillScreen(dark);
  text(24, 24, title, ink, 3);
  for (unsigned i = 0; i < count && i < 12; ++i) text(24, 78 + 29 * i, lines[i], dim);
  gfx.flush(true);
}

void displayMenu(const char* title, const char* status, const char* const* lines, unsigned count, int selected,
                 const char* footer) {
  static char previousFooter[40] = {};
  if (count > 7) count = 7;
  const pocket::MenuChanges changes = menuSnapshot.update(title, status, lines, count, selected);
  const bool footerChanged = changes.full || strncmp(footer, previousFooter, sizeof(previousFooter) - 1);
  if (!changes.any() && !footerChanged) return;
  if (changes.full) gfx.fillScreen(dark);
  if (footerChanged) {
    snprintf(previousFooter, sizeof(previousFooter), "%s", footer);
    rect(24, 442, 432, 24, dark);
    text(24, 442, fitText(footer, 36).c_str(), dim);
  }
  if (changes.title) {
    text(24, 20, title, ink, 3);
    text(420, 24, "X", ink, 3);
  }
  if (changes.status) {
    rect(24, 60, 432, 24, dark);
    text(24, 60, fitText(status, 36).c_str(), dim);
  }
  for (unsigned i = 0; i < 7; ++i) {
    if (!(changes.rows & (1u << i))) continue;
    if (i < count && lines[i][0]) label(24, 102 + 46 * i, fitText(lines[i], 34).c_str(), selected == static_cast<int>(i));
    else rect(24, 102 + 46 * i, 432, 38, dark);
  }
  gfx.flush(true);
}

void displayError(const char* message) {
  char wrapped[5][40] = {};
  const char* lines[8] = {};
  unsigned line = 0, column = 0;
  if (message) for (const char* p = message; *p && line < 5; ++p) {
    if (*p == ' ' && column == 0) continue;
    if (column >= 36 && *p == ' ') { ++line; column = 0; continue; }
    if (column >= 39) { ++line; column = 0; if (line >= 5) break; }
    wrapped[line][column++] = *p;
  }
  unsigned count = 0;
  for (unsigned i = 0; i <= line && i < 5; ++i) if (wrapped[i][0]) lines[count++] = wrapped[i];
  lines[count++] = "";
  lines[count++] = "Touch: return to the menu.";
  lines[count++] = "Check serial output for details.";
  displayText("MSX error", lines, count);
}

void displayFrame(const uint8_t* pixels, int width, int height, const uint32_t* palette, int stride) {
  if (!pixels || !palette || width != 256 || height != 240 || stride < width) return;
  // The running machine has no header or footer, only black 4:3 letterbox bars.
  if (!paletteReady) { rect(0, 0, 480, 60, 0); rect(0, 420, 480, 60, 0); }
  if (!paletteReady || memcmp(palette, oldPalette, sizeof(oldPalette))) {
    for (unsigned i = 0; i < 256; ++i) {
      const uint32_t c = palette[i];
      colors[i] = RGB565((c >> 16) & 255, (c >> 8) & 255, c & 255);
    }
    memcpy(oldPalette, palette, sizeof(oldPalette)); paletteReady = true;
  }
  uint16_t* fb = gfx.getFramebuffer();
  if (!fb) return;
  for (int y = 0; y < height; ++y) {
    const uint8_t* source = pixels + y * stride;
    for (int x = 0; x < width; ++x) converted[x] = colors[source[x]];
    for (int x = 0; x < 480; ++x) rows[x] = converted[(x * 256) / 480];
    const int top = 60 + y * 3 / 2;
    const int bottom = 60 + (y + 1) * 3 / 2;
    for (int line = top; line < bottom; ++line)
      memcpy(fb + line * 480, rows, 480 * sizeof(uint16_t));
  }
  gfx.flush(true);
}
}
