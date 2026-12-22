#pragma once
#include <stddef.h>
#include <string>

namespace pocket {
constexpr const char* StorageRoot = "/sdcard";

struct Entry { std::string name; bool directory; };

inline char lowerAscii(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c; }

inline bool isCartridgeName(const std::string& name) {
  if (name.size() < 5) return false;
  std::string extension = name.substr(name.size() - 4);
  for (char& c : extension) c = lowerAscii(c);
  return extension == ".rom" || extension == ".mx1" || extension == ".mx2";
}

// Folders first, then names without regard to case.
inline bool entryLess(const Entry& a, const Entry& b) {
  if (a.directory != b.directory) return a.directory;
  for (size_t i = 0; i < a.name.size() && i < b.name.size(); ++i) {
    const char x = lowerAscii(a.name[i]), y = lowerAscii(b.name[i]);
    if (x != y) return x < y;
  }
  return a.name.size() < b.name.size();
}

inline std::string parentDirectory(const std::string& path) {
  const size_t slash = path.rfind('/');
  if (slash == std::string::npos || slash <= std::string(StorageRoot).size()) return StorageRoot;
  return path.substr(0, slash);
}

// Shortens text to the columns available, keeping the end of paths visible.
inline std::string fitText(const std::string& text, size_t columns, bool keepEnd = false) {
  if (text.size() <= columns) return text;
  if (columns <= 2) return text.substr(0, columns);
  if (keepEnd) return ".." + text.substr(text.size() - (columns - 2));
  return text.substr(0, columns - 2) + "..";
}

inline unsigned pageCount(unsigned items, unsigned perPage) {
  return items && perPage ? (items + perPage - 1) / perPage : 1;
}
}
