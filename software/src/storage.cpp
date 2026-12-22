#include "pocket.h"
#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include <Preferences.h>
#include <dirent.h>
#include <strings.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

namespace {
bool ready = false;
SPIClass card(HSPI);
}

namespace pocket {
bool storageBegin() {
  pinMode(42, OUTPUT); digitalWrite(42, HIGH);
  card.begin(48, 41, 47, 42);
  ready = SD.begin(42, card, 1000000, "/sdcard", 2);
  if (!ready) Serial.println("SD: FAT32 mount failed (check card, CS42, SCK48, MOSI47, MISO41)");
  else Serial.printf("SD: %llu MiB\n", SD.cardSize() / (1024 * 1024));
  return ready;
}
bool storageReady() { return ready; }
bool storageFile(const char* path) {
  struct stat info;
  return ready && path && stat(path, &info) == 0 && S_ISREG(info.st_mode) && info.st_size > 0;
}
void storageList(const char* directory, char names[][64], unsigned capacity, unsigned& count) {
  count = 0;
  if (!ready || !directory) return;
  DIR* dir = opendir(directory);
  if (!dir) { Serial.printf("SD: cannot list %s\n", directory); return; }
  while (dirent* entry = readdir(dir)) {
    if (count >= capacity) break;
    if (entry->d_name[0] == '.') continue;
    char path[192]; snprintf(path, sizeof(path), "%s/%s", directory, entry->d_name);
    struct stat info;
    if (stat(path, &info) || !S_ISREG(info.st_mode)) continue;
    const char* extension = strrchr(entry->d_name, '.');
    if (!extension || (strcasecmp(extension, ".rom") && strcasecmp(extension, ".dsk") && strcasecmp(extension, ".cas"))) continue;
    snprintf(names[count++], 64, "%s", entry->d_name);
  }
  closedir(dir);
}
void configLoad(Config& config) {
  Preferences prefs;
  if (!prefs.begin("msxpocket", false)) return;
  config.model = prefs.getInt("model", config.model);
  config.ram = prefs.getInt("ram", config.ram);
  char bios[64] = {}, rom[128] = {};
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
  prefs.putString("bios", config.bios); prefs.putString("rom", config.rom);
  prefs.end();
}
}
