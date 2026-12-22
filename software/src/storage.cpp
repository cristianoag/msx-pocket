#include "pocket.h"
#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include <Preferences.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <algorithm>

namespace {
bool ready = false;
SPIClass card(HSPI);
}

namespace pocket {
void storagePrepare() {
  // SCK/MOSI also drive the LCD setup; keep the card deselected during it.
  pinMode(42, OUTPUT); digitalWrite(42, HIGH);
}
bool storageBegin() {
  storagePrepare();
  card.begin(48, 41, 47, 42);
  // 4 MHz reads fail on this shared wiring; 1 MHz is reliable.
  const uint32_t speeds[] = {1000000, 400000};
  ready = false;
  for (uint32_t speed : speeds) {
    ready = SD.begin(42, card, speed, StorageRoot, 5);
    if (ready) {
      Serial.printf("SD: %llu MiB at %lu kHz\n", SD.cardSize() / (1024 * 1024),
                    static_cast<unsigned long>(speed / 1000));
      return true;
    }
    SD.end();
    delay(100);
  }
  Serial.println("SD: FAT32 mount failed (check card, CS42, SCK48, MOSI47, MISO41)");
  return false;
}
bool storageRemount() {
  SD.end();
  ready = false;
  return storageBegin();
}
bool storageReady() { return ready; }
bool storageFile(const char* path) {
  struct stat info;
  return ready && path && stat(path, &info) == 0 && S_ISREG(info.st_mode) && info.st_size > 0;
}
bool storageList(const char* directory, std::vector<Entry>& entries) {
  constexpr size_t capacity = 1000;
  entries.clear();
  if (!ready || !directory) return false;
  DIR* dir = opendir(directory);
  if (!dir) { Serial.printf("SD: cannot list %s\n", directory); return false; }
  while (dirent* entry = readdir(dir)) {
    if (entries.size() >= capacity) { Serial.printf("SD: %s truncated to %u entries\n", directory, static_cast<unsigned>(capacity)); break; }
    if (entry->d_name[0] == '.' || !strcmp(entry->d_name, "System Volume Information")) continue;
    const bool folder = entry->d_type == DT_DIR;
    if (!folder && !isCartridgeName(entry->d_name)) continue;
    entries.push_back({entry->d_name, folder});
  }
  closedir(dir);
  std::sort(entries.begin(), entries.end(), entryLess);
  return true;
}
void configLoad(Config& config) {
  Preferences prefs;
  if (!prefs.begin("msxpocket", false)) return;
  config.model = prefs.getInt("model", config.model);
  config.ram = prefs.getInt("ram", config.ram);
  config.audio = prefs.getBool("audio", config.audio);
  char bios[64] = {}, rom[256] = {};
  if (prefs.isKey("bios") && prefs.getString("bios", bios, sizeof(bios))) snprintf(config.bios, sizeof(config.bios), "%s", bios);
  if (prefs.isKey("rom") && prefs.getString("rom", rom, sizeof(rom))) snprintf(config.rom, sizeof(config.rom), "%s", rom);
  prefs.end();
  if (config.model < 0 || config.model > 2) config.model = 0;
  if (config.ram != 4 && config.ram != 8 && config.ram != 16 && config.ram != 32) config.ram = 4;
}
void configSave(const Config& config) {
  Preferences prefs;
  if (!prefs.begin("msxpocket", false)) { Serial.println("Settings: cannot open NVS"); return; }
  prefs.putInt("model", config.model); prefs.putInt("ram", config.ram);
  prefs.putBool("audio", config.audio);
  prefs.putString("bios", config.bios); prefs.putString("rom", config.rom);
  prefs.end();
}
}
