#pragma once
#include <stdint.h>
#include <string.h>

namespace pocket {
struct MenuChanges {
  bool full = false;
  bool title = false;
  bool status = false;
  uint8_t rows = 0;
  bool any() const { return full || title || status || rows; }
};

class MenuSnapshot {
public:
  void clear() { valid = false; }
  MenuChanges update(const char* title, const char* status, const char* const* lines, unsigned count, int selected) {
    MenuChanges changes;
    if (count > 7) count = 7;
    if (!valid || strcmp(title, previousTitle)) {
      changes.full = true;
      changes.title = true;
      changes.status = true;
      changes.rows = static_cast<uint8_t>((1u << count) - 1);
    } else {
      changes.status = strcmp(status, previousStatus) != 0;
      for (unsigned i = 0; i < 7; ++i) {
        if ((i < count && (i >= previousCount || strcmp(lines[i], previousLines[i]) ||
                           (selected == static_cast<int>(i)) != previousActive[i])) ||
            (i >= count && i < previousCount))
          changes.rows |= static_cast<uint8_t>(1u << i);
      }
    }
    if (changes.any()) {
      copy(previousTitle, title, sizeof(previousTitle));
      copy(previousStatus, status, sizeof(previousStatus));
      for (unsigned i = 0; i < 7; ++i) {
        if (i < count) copy(previousLines[i], lines[i], sizeof(previousLines[i]));
        else previousLines[i][0] = 0;
        previousActive[i] = i < count && selected == static_cast<int>(i);
      }
      previousCount = count;
      valid = true;
    }
    return changes;
  }

private:
  static void copy(char* target, const char* source, unsigned size) {
    if (!source) { target[0] = 0; return; }
    unsigned i = 0;
    while (i + 1 < size && source[i]) { target[i] = source[i]; ++i; }
    target[i] = 0;
  }
  bool valid = false;
  unsigned previousCount = 0;
  char previousTitle[48] = {};
  char previousStatus[100] = {};
  char previousLines[7][96] = {};
  bool previousActive[7] = {};
};
}
