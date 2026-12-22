#include "keyboard.h"
#include "menu.h"
#include "bluetooth.h"
#include "browser.h"
#include <cassert>
#include <cstring>
#include <iostream>
#include <algorithm>
#include <vector>

int main() {
  pocket::KeyState keys;
  assert(keys.matrix[0] == 0xff);
  const uint8_t a[] = {0, 0, 4, 0, 0, 0, 0, 0};
  assert(keys.report(a, sizeof(a)));
  assert(keys.matrix[2] == 0xbf);
  assert(keys.matrix[6] == 0xff);
  const uint8_t modifiers[] = {0x22 | 0x11 | 0x04 | 0x40, 0, 0, 0, 0, 0, 0, 0};
  assert(keys.report(modifiers, sizeof(modifiers)));
  assert(keys.matrix[6] == 0xe8);
  const uint8_t f6[] = {0, 0, 63, 0, 0, 0, 0, 0};
  assert(keys.report(f6, sizeof(f6)));
  assert(keys.matrix[6] == 0xde);
  assert(keys.takeMenu() == 0);
  const uint8_t f12[] = {0, 0, 69, 0, 0, 0, 0, 0};
  assert(keys.report(f12, sizeof(f12)));
  assert(keys.takeMenu() == 69);
  assert(keys.report(f12, sizeof(f12)));
  assert(keys.takeMenu() == 0);
  assert(!keys.report(a, 7));
  assert(!keys.report(nullptr, 8));
  const uint8_t rollover[] = {0, 0, 1, 0, 0, 0, 0, 0};
  assert(!keys.report(rollover, sizeof(rollover)));
  const uint8_t id[] = {1, 0, 0, 4, 0, 0, 0, 0, 0};
  assert(pocket::keyboardReport(id, sizeof(id)));
  assert(pocket::reportBytes(id, sizeof(id)) == id + 1);
  assert(pocket::keyboardReport(a, sizeof(a)));
  assert(pocket::reportBytes(a, sizeof(a)) == a);
  keys.clear();
  assert(keys.matrix[2] == 0xff);
  assert(pocket::isKeyboardName("Bluetooth KEYBOARD 123"));
  assert(!pocket::isKeyboardName("Headphones"));
  assert(pocket::videoScale(0, 480) == 0);
  assert(pocket::videoScale(255, 480) == 478);
  pocket::MenuSnapshot menu;
  const char* lines[] = {"Boot", "Bluetooth"};
  auto changes = menu.update("MSX", "Idle", lines, 2, 0);
  assert(changes.full && changes.title && changes.status && changes.rows == 3);
  for (unsigned i = 0; i < 100; ++i) assert(!menu.update("MSX", "Idle", lines, 2, 0).any());
  changes = menu.update("MSX", "Idle", lines, 2, 1);
  assert(!changes.full && !changes.status && changes.rows == 3);
  assert(!menu.update("MSX", "Idle", lines, 2, 1).any());
  changes = menu.update("MSX", "Scanning", lines, 2, 1);
  assert(changes.status && !changes.rows && !changes.full);
  const char* updated[] = {"Boot", "Keyboard found"};
  changes = menu.update("MSX", "Scanning", updated, 2, 1);
  assert(!changes.status && changes.rows == 2);
  changes = menu.update("MSX", "Scanning", updated, 1, 0);
  assert(changes.rows == 3);
  changes = menu.update("Bluetooth", "Scanning", updated, 1, 0);
  assert(changes.full);
  menu.clear();
  assert(menu.update("Bluetooth", "Scanning", updated, 1, 0).full);
  assert(pocket::legacyConnectable(0));
  assert(pocket::legacyConnectable(1));
  assert(pocket::legacyConnectable(4));
  assert(!pocket::legacyConnectable(2));
  assert(!pocket::legacyConnectable(3));
  assert(pocket::candidateRank(true, 0, "") == 3);
  assert(pocket::candidateRank(false, 0x03c1, "") == 3);
  assert(pocket::candidateRank(false, 0, "Magic Keyboard") == 2);
  assert(pocket::candidateRank(false, 0, "BT KBD") == 2);
  assert(pocket::candidateRank(false, 0, "Phone") == 1);
  assert(pocket::candidateRank(false, 0, "") == 0);
  const uint8_t ranks[] = {3, 1, 0};
  assert(pocket::candidateReplacement(ranks, 3, 2) == 2);
  assert(pocket::candidateReplacement(ranks, 3, 0) == -1);
  assert(pocket::candidatePosition(ranks, 3, 3) == 1);
  assert(pocket::candidatePosition(ranks, 3, 0) == 3);
  assert(pocket::isCartridgeName("Nemesis.ROM"));
  assert(pocket::isCartridgeName("game.mx2"));
  assert(!pocket::isCartridgeName("disk.dsk"));
  assert(!pocket::isCartridgeName(".rom"));
  std::vector<pocket::Entry> entries = {{"zeta.rom", false}, {"Beta.rom", false}, {"konami", true}, {"alpha.rom", false}};
  std::sort(entries.begin(), entries.end(), pocket::entryLess);
  assert(entries[0].name == "konami" && entries[1].name == "alpha.rom");
  assert(entries[2].name == "Beta.rom" && entries[3].name == "zeta.rom");
  assert(pocket::parentDirectory("/sdcard/msx/roms") == "/sdcard/msx");
  assert(pocket::parentDirectory("/sdcard/msx") == "/sdcard");
  assert(pocket::parentDirectory("/sdcard") == "/sdcard");
  assert(pocket::fitText("abcdef", 6) == "abcdef");
  assert(pocket::fitText("abcdefgh", 6) == "abcd..");
  assert(pocket::fitText("abcdefgh", 6, true) == "..efgh");
  assert(pocket::pageCount(0, 5) == 1);
  assert(pocket::pageCount(5, 5) == 1);
  assert(pocket::pageCount(6, 5) == 2);
  const uint8_t backspace[] = {0, 0, 42, 0, 0, 0, 0, 0};
  assert(keys.report(backspace, sizeof(backspace)));
  assert(keys.takeMenu() == 42);
  std::cout << "Portable keyboard and display tests passed\n";
}
