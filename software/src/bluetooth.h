#pragma once
#include <stdint.h>
#include <string.h>

namespace pocket {
inline bool legacyConnectable(uint8_t type) {
  // Standard undirected (0), directed (1), and low-duty/scan response (4).
  // Scan-only (2) and non-connectable (3) are deliberately excluded.
  return type == 0 || type == 1 || type == 4;
}

inline unsigned candidateRank(bool hid, uint16_t appearance, const char* name) {
  if (hid || appearance == 0x03c1) return 3;
  if (name && *name) {
    for (const char* p = name; *p; ++p) {
      auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c; };
      if (lower(p[0]) == 'k' && p[1] && lower(p[1]) == 'e' &&
          p[2] && lower(p[2]) == 'y' && p[3] && lower(p[3]) == 'b') return 2;
      if (lower(p[0]) == 'k' && p[1] && lower(p[1]) == 'b' &&
          p[2] && lower(p[2]) == 'd') return 2;
    }
    return 1;
  }
  return 0;
}

inline int candidateReplacement(const uint8_t* ranks, unsigned count, unsigned rank) {
  if (!rank) return -1;
  int lowest = -1;
  for (unsigned i = 0; i < count; ++i)
    if (ranks[i] < rank && (lowest < 0 || ranks[i] < ranks[lowest])) lowest = static_cast<int>(i);
  return lowest;
}

inline unsigned candidatePosition(const uint8_t* ranks, unsigned count, unsigned rank) {
  for (unsigned i = 0; i < count; ++i) if (ranks[i] < rank) return i;
  return count;
}
}
