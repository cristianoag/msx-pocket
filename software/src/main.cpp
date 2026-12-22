#include "pocket.h"
#include "MsxCore.h"
#include "MsxPlatform.h"
#include <Arduino.h>
#include <stdio.h>
#include <string.h>

namespace {
using pocket::Config;
Config config;
bool running = false, exitRequested = false, bootRequested = false, audioEnabled = false;
// Stops the idle timer from retrying a boot that just failed.
bool bootFailed = false;
constexpr uint32_t MenuIdleMs = 5000;
char errorText[512] = {};
char touchStatus[70] = "Touch unavailable";
constexpr unsigned RomsPerPage = 5;
std::string romFolder;
std::vector<pocket::Entry> romEntries;
bool romFolderReadable = false;
unsigned romPage = 0;
unsigned bluetoothPage = 0;
int selected = 0;
bool rowEnabled[7] = {};
enum Page { Home, Bluetooth, Bios, Roms, Model, Ram, Passkey };
Page page = Home;
unsigned passDigits = 0;
uint32_t passValue = 0;

bool fileAt(const char* dir, const char* name) {
  char path[192]; snprintf(path, sizeof(path), "%s/%s", dir, name); return pocket::storageFile(path);
}
bool biosReady() {
  if (config.model == 0) return fileAt(config.bios, "MSX.ROM");
  if (config.model == 1) return fileAt(config.bios, "MSX2.ROM") && fileAt(config.bios, "MSX2EXT.ROM");
  return fileAt(config.bios, "OMEGA.ROM") || fileAt(config.bios, "PANASONIC.ROM") ||
         (fileAt(config.bios, "MSX2P.ROM") && fileAt(config.bios, "MSX2PEXT.ROM"));
}
void report(const char* message) {
  snprintf(errorText, sizeof(errorText), "%s", message);
  Serial.printf("MSX: %s\n", message);
}
void listCommand(const char* command) {
  if (!strcmp(command, "sd mount")) { pocket::storageRemount(); return; }
  if (strncmp(command, "sd ls", 5)) { Serial.println("SD: commands: sd mount | sd ls [/sdcard/folder]"); return; }
  const char* path = command[5] == ' ' ? command + 6 : pocket::StorageRoot;
  std::vector<pocket::Entry> entries;
  if (!pocket::storageList(path, entries)) { Serial.println("SD: not mounted or folder missing"); return; }
  Serial.printf("SD: %s has %u entries\n", path, static_cast<unsigned>(entries.size()));
  for (const pocket::Entry& entry : entries) Serial.printf("  %s%s\n", entry.name.c_str(), entry.directory ? "/" : "");
}
void serialCommands() {
  static char line[300];
  static unsigned length = 0;
  while (Serial.available()) {
    const char c = static_cast<char>(Serial.read());
    if (c == '\r' || c == '\n') {
      if (length) {
        line[length] = 0; length = 0;
        if (!strncmp(line, "sd", 2)) listCommand(line);
        else pocket::bluetoothCommand(line);
      }
    } else if (length + 1 < sizeof(line)) line[length++] = c;
    else length = 0;
  }
}
int hit(const pocket::Point& point) {
  if (!point.down || point.x < 24 || point.x > 456 || point.y < 102 || point.y >= 424) return -1;
  return (point.y - 102) / 46;
}
unsigned ejectRows() { return config.rom[0] ? 1 : 0; }
unsigned romItems() { return static_cast<unsigned>(romEntries.size()) + ejectRows(); }
void openFolder(const std::string& path) {
  romFolder = path; romPage = 0; selected = 1;
  romFolderReadable = pocket::storageList(romFolder.c_str(), romEntries);
  std::vector<pocket::Entry> probe;
  // An unreadable root means the card was swapped or removed.
  if (!romFolderReadable && !pocket::storageList(pocket::StorageRoot, probe) && pocket::storageRemount())
    romFolderReadable = pocket::storageList(romFolder.c_str(), romEntries);
}
void openBrowser() {
  page = Roms;
  if (!pocket::storageReady()) pocket::storageBegin();
  openFolder(config.rom[0] ? pocket::parentDirectory(config.rom) : std::string("/sdcard/msx/roms"));
  if (!romFolderReadable && pocket::storageReady()) openFolder(pocket::StorageRoot);
}
void folderUp() {
  if (romFolder == pocket::StorageRoot) { page = Home; selected = 3; return; }
  const std::string child = romFolder.substr(romFolder.rfind('/') + 1);
  openFolder(pocket::parentDirectory(romFolder));
  for (unsigned i = 0; i < romEntries.size(); ++i) {
    if (romEntries[i].name != child) continue;
    const unsigned item = i + ejectRows();
    romPage = item / RomsPerPage; selected = 1 + item % RomsPerPage;
    break;
  }
}
void turnPage(int step) {
  const unsigned pages = pocket::pageCount(romItems(), RomsPerPage);
  romPage = (romPage + pages + step) % pages;
}
void saveConfig() { bootFailed = false; pocket::configSave(config); }
void selectCartridge(const std::string& path) {
  if (!path.empty()) {
    if (path.size() >= sizeof(config.rom)) { report("Cartridge path is too long; shorten the file or folder names."); return; }
    char error[MsxFileErrorCapacity];
    if (!MsxValidateCartridge(path.c_str(), error, sizeof(error))) { report(error); return; }
  }
  snprintf(config.rom, sizeof(config.rom), "%s", path.c_str());
  saveConfig();
  page = Home; selected = 0;
  // A cartridge change needs a cold boot of the running machine.
  if (running) { exitRequested = true; bootRequested = true; }
}
void moveSelection(int step) {
  for (int i = 0; i < 7; ++i) {
    selected = (selected + step + 7) % 7;
    if (rowEnabled[selected]) return;
  }
}
void refresh() {
  const char* lines[7] = {};
  unsigned count = 0;
  bool placeholder = false;
  static std::string folderStatus;
  const char* title = "MSX Pocket";
  const char* status = pocket::bluetoothStatus();
  if (pocket::bluetoothNeedsPasskey()) page = Passkey;
  else if (page == Passkey && !passDigits) page = Bluetooth;
  if (page == Home) {
    static char boot[70], bios[70], rom[70], model[70], audio[70], storage[70];
    snprintf(boot, sizeof(boot), "%s", running ? "Resume emulator" : (biosReady() ? "Boot MSX" : "Boot MSX (BIOS required)"));
    snprintf(bios, sizeof(bios), "BIOS: %s", config.bios);
    snprintf(rom, sizeof(rom), "Cartridge: %s", config.rom[0] ? strrchr(config.rom, '/') ? strrchr(config.rom, '/') + 1 : config.rom : "none");
    snprintf(model, sizeof(model), "Machine / RAM: MSX%s / %d KiB", config.model == 0 ? "1" : config.model == 1 ? "2" : "2+", config.ram * 16);
    snprintf(audio, sizeof(audio), "Audio: %s", audioEnabled ? "ON" : "OFF");
    snprintf(storage, sizeof(storage), "%s | %s", pocket::storageReady() ? "SD OK" : "SD: tap to retry", touchStatus);
    lines[0] = boot; lines[1] = "Bluetooth keyboard"; lines[2] = bios; lines[3] = rom;
    lines[4] = model; lines[5] = audio; lines[6] = running ? "Stop emulator / return" : storage; count = 7;
  } else if (page == Bluetooth) {
    title = "Bluetooth keyboard"; static char items[7][70];
    if (pocket::bluetoothScanning()) snprintf(items[0], 70, "Stop scan");
    else snprintf(items[0], 70, "Scan for keyboards");
    snprintf(items[1], 70, "%s", pocket::bluetoothConnected() ? "Connected" : pocket::bluetoothHasSaved() ? "Reconnect saved keyboard" : "No saved keyboard");
    snprintf(items[2], 70, "Forget / unpair keyboard");
    lines[0] = items[0]; lines[1] = items[1]; lines[2] = items[2]; count = 3;
    for (unsigned i = 0; i < 3; ++i) {
      pocket::Device device;
      if (pocket::bluetoothDevice(bluetoothPage * 3 + i, device)) {
        snprintf(items[3 + i], 70, "%s (%d)", device.name, device.rssi);
        lines[count++] = items[3 + i];
      }
    }
    if (pocket::bluetoothCount() > 3) { snprintf(items[6], 70, "More keyboards / next page"); lines[count++] = items[6]; }
  } else if (page == Bios) {
    title = "BIOS directory";
    lines[0] = "/sdcard/msx/bios"; lines[1] = "/sdcard/msx/bios/expert"; lines[2] = "/sdcard/msx/bios/hotbit";
    lines[3] = "/sdcard/msx/bios/fs-a1f"; lines[4] = "/sdcard/msx/bios/fs-a1fx";
    lines[5] = "/sdcard/msx/bios/fs-a1wsx"; lines[6] = "/sdcard/msx/bios/omega"; count = 7;
  } else if (page == Roms) {
    title = "Select cartridge"; static std::string items[5]; static char pager[40];
    if (!romFolderReadable) {
      status = pocket::storageReady() ? "Cannot open this folder" : "No SD card? Unplug and replug USB";
      lines[0] = "< Back to main menu";
      lines[1] = pocket::storageReady() ? "Go to SD card root" : "Retry SD card"; count = 2;
    } else {
      const std::string shown = romFolder.substr(strlen(pocket::StorageRoot));
      folderStatus = pocket::fitText("SD:" + (shown.empty() ? std::string("/") : shown), 36, true);
      status = folderStatus.c_str();
      lines[0] = romFolder == pocket::StorageRoot ? "< Back to main menu" : "< Up one folder";
      for (unsigned i = 0; i < RomsPerPage; ++i) {
        const unsigned item = romPage * RomsPerPage + i;
        if (item >= romItems()) items[i].clear();
        else if (item < ejectRows()) items[i] = "[ Eject cartridge ]";
        else {
          const pocket::Entry& entry = romEntries[item - ejectRows()];
          items[i] = entry.directory ? "[" + pocket::fitText(entry.name, 32) + "]" : entry.name;
        }
        lines[1 + i] = items[i].c_str();
      }
      count = 1 + RomsPerPage;
      if (!romItems()) { lines[1] = "No folders or .rom files here"; placeholder = true; }
      const unsigned pages = pocket::pageCount(romItems(), RomsPerPage);
      if (pages > 1) {
        snprintf(pager, sizeof(pager), "<< Prev    Page %u/%u    Next >>", romPage + 1, pages);
        lines[count++] = pager;
      }
    }
  } else if (page == Model) {
    title = "Machine / RAM";
    lines[0] = "MSX1 / 64 KiB"; lines[1] = "MSX2 / 128 KiB"; lines[2] = "MSX2+ / 512 KiB";
    lines[3] = "Change RAM (current model)"; lines[4] = "Back"; count = 5;
  } else if (page == Ram) {
    title = "RAM size";
    lines[0] = "64 KiB"; lines[1] = "128 KiB"; lines[2] = "256 KiB"; lines[3] = "512 KiB"; lines[4] = "Back"; count = 5;
  } else if (page == Passkey) {
    title = "Bluetooth pairing"; static char pin[70];
    if (pocket::bluetoothConfirmRequested()) {
      snprintf(pin, sizeof(pin), "Compare PIN: %06lu", static_cast<unsigned long>(pocket::bluetoothPasskeyValue()));
      lines[0] = pin; lines[1] = "Yes, PIN matches"; lines[2] = "No, cancel"; count = 3;
    } else {
      snprintf(pin, sizeof(pin), "PIN: %06lu", static_cast<unsigned long>(passValue));
      lines[0] = pin; lines[1] = "1  2  3  4  5  6  7  8  9  0";
      lines[2] = "Use keyboard: type PIN, Enter"; lines[3] = "Clear PIN"; lines[4] = "Submit PIN"; count = 5;
    }
  }
  for (unsigned i = 0; i < 7; ++i) rowEnabled[i] = i < count && lines[i][0];
  if (placeholder) rowEnabled[1] = false;
  if (selected < 0 || selected >= 7 || !rowEnabled[selected]) selected = 0;
  const char* footer = "MSX starts after 5 s idle";
  if (running) footer = "F12 or 5 s idle: back to MSX";
  else if (bootFailed) footer = "Boot failed: check the settings";
  else if (!pocket::storageReady()) footer = "Cannot boot: SD card not detected";
  else if (!biosReady()) footer = "Cannot boot: BIOS files missing";
  pocket::displayMenu(title, status, lines, count, selected, footer);
}
void choose(int index) {
  if (index < 0) return;
  selected = index;
  if (page == Home) {
    switch (index) {
      case 0:
        if (running) return;
        if (!biosReady()) { report("Missing BIOS. Copy your own BIOS into the selected SD directory."); return; }
        bootFailed = false; bootRequested = true; return;
      case 1: page = Bluetooth; selected = 0; break;
      case 2: page = Bios; selected = 0; break;
      case 3: openBrowser(); break;
      case 4: page = Model; selected = 0; break;
      case 5:
        if (audioEnabled) { pocket::audioStop(); audioEnabled = false; } else audioEnabled = pocket::audioBegin();
        config.audio = audioEnabled; saveConfig();
        break;
      case 6:
        if (running) exitRequested = true;
        else if (!pocket::storageReady()) pocket::storageBegin();
        break;
    }
  } else if (page == Bluetooth) {
    if (index == 0) { if (pocket::bluetoothScanning()) pocket::bluetoothStop(); else { bluetoothPage = 0; pocket::bluetoothScan(); } }
    if (index == 1 && pocket::bluetoothHasSaved() && !pocket::bluetoothConnected()) pocket::bluetoothReconnect();
    if (index == 2) pocket::bluetoothForget();
    if (index >= 3 && index <= 5) pocket::bluetoothConnect(bluetoothPage * 3 + index - 3);
    if (index == 6 && pocket::bluetoothCount() > 3) {
      bluetoothPage = (bluetoothPage + 1) % ((pocket::bluetoothCount() + 2) / 3);
    }
  } else if (page == Bios) {
    const char* paths[] = {"/sdcard/msx/bios", "/sdcard/msx/bios/expert", "/sdcard/msx/bios/hotbit",
                           "/sdcard/msx/bios/fs-a1f", "/sdcard/msx/bios/fs-a1fx", "/sdcard/msx/bios/fs-a1wsx", "/sdcard/msx/bios/omega"};
    snprintf(config.bios, sizeof(config.bios), "%s", paths[index]); saveConfig(); page = Home; selected = 2;
  } else if (page == Roms) {
    if (!romFolderReadable) {
      if (index == 0) { page = Home; selected = 3; }
      else if (pocket::storageReady()) openFolder(pocket::StorageRoot);
      else openBrowser();
    } else if (index == 0) folderUp();
    else if (index <= static_cast<int>(RomsPerPage)) {
      const unsigned item = romPage * RomsPerPage + index - 1;
      if (item >= romItems()) return;
      if (item < ejectRows()) { selectCartridge(""); return; }
      const pocket::Entry entry = romEntries[item - ejectRows()];
      if (entry.directory) openFolder(romFolder + "/" + entry.name);
      else selectCartridge(romFolder + "/" + entry.name);
    } else turnPage(1);
  } else if (page == Model) {
    if (index < 3) { config.model = index; config.ram = index == 2 ? 32 : index == 1 ? 8 : 4; saveConfig(); page = Home; selected = 4; }
    if (index == 3) { page = Ram; selected = 0; }
    if (index == 4) { page = Home; selected = 4; }
  } else if (page == Ram) {
    if (index < 4) { config.ram = 4 << index; saveConfig(); page = Home; selected = 4; }
    if (index == 4) { page = Home; selected = 4; }
  } else if (page == Passkey) {
    if (pocket::bluetoothConfirmRequested()) {
      if (index == 1) pocket::bluetoothConfirm(true);
      if (index == 2) pocket::bluetoothConfirm(false);
    } else if (index == 3) { passValue = 0; passDigits = 0; }
    else if (index == 4 && passDigits >= 4) { pocket::bluetoothPasskey(passValue); passValue = 0; passDigits = 0; }
  }
}
void menu() {
  if (!running) page = Home;
  pocket::bluetoothClear();
  bool dirty = true;
  unsigned last = millis();
  uint32_t lastActivity = millis();
  while (true) {
    serialCommands();
    if (dirty || millis() - last > 500) { refresh(); dirty = false; last = millis(); }
    if (errorText[0]) {
      pocket::displayError(errorText);
      delay(200);
      while (!pocket::touchPoint().down && !pocket::bluetoothMenu()) delay(20);
      errorText[0] = 0; dirty = true; lastActivity = millis(); continue;
    }
    if (bootRequested || exitRequested) return;
    // A scan or PIN request is waiting for the user's keyboard, not an idle menu.
    if (pocket::bluetoothScanning() || pocket::bluetoothNeedsPasskey()) lastActivity = millis();
    if (millis() - lastActivity >= MenuIdleMs) {
      if (running) return;
      if (!bootFailed && biosReady()) { bootRequested = true; return; }
      lastActivity = millis();
    }
    pocket::Point point = pocket::touchPoint();
    if (point.down) {
      lastActivity = millis();
      if (point.x >= 420 && point.y <= 80) { if (page != Home) { page = Home; selected = 0; dirty = true; } else if (running) return; }
      else if (page == Passkey && !pocket::bluetoothConfirmRequested() && point.y >= 148 && point.y < 186) {
        int digit = (point.x - 34) / 42;
        if (digit >= 0 && digit < 10 && passDigits < 6) { passValue = passValue * 10 + ((digit + 1) % 10); ++passDigits; dirty = true; }
      } else {
        const int index = hit(point);
        if (index >= 0 && rowEnabled[index]) {
          if (page == Roms && index == 6) turnPage(point.x < 240 ? -1 : 1);
          else choose(index);
          dirty = true;
          if (running && page == Home && index == 0) return;
        }
      }
    }
    const uint8_t key = pocket::bluetoothMenu();
    if (key) {
      lastActivity = millis();
      if (key == 69) { if (running) return; }
      else if (key == 41) { if (page != Home) { page = Home; selected = 0; dirty = true; } else if (running) return; }
      else if (key == 81) { moveSelection(1); dirty = true; }
      else if (key == 82) { moveSelection(-1); dirty = true; }
      else if (page == Roms && (key == 75 || key == 80)) { turnPage(-1); dirty = true; }
      else if (page == Roms && (key == 78 || key == 79)) { turnPage(1); dirty = true; }
      else if (page == Roms && key == 42) { folderUp(); dirty = true; }
      else if (key == 40) { if (page == Passkey && passDigits >= 4) { pocket::bluetoothPasskey(passValue); passValue = 0; passDigits = 0; } else choose(selected); dirty = true; if (running && page == Home && selected == 0) return; }
      if (page == Passkey && !pocket::bluetoothConfirmRequested()) {
        uint8_t digit = 10;
        if (key >= 30 && key <= 39) digit = key == 39 ? 0 : key - 29;
        if (key >= 89 && key <= 98) digit = key == 98 ? 0 : key - 88;
        if (digit < 10 && passDigits < 6) { passValue = passValue * 10 + digit; ++passDigits; dirty = true; }
      }
    }
    delay(15);
  }
}
}

void msxPresent(const uint8_t* pixels, int width, int height, const uint32_t* palette, int stride) {
  // As on a real MSX monitor: full width, with a thin strip of the MSX border above
  // and below. 218 of the 240 frame lines, centred on both 192 and 212 line modes.
  constexpr int First = 5, Lines = 218;
  if (height < First + Lines) return;
  pocket::displayFrame(pixels + First * stride, width, Lines, palette, stride);
}
void msxPollKeyboard(uint8_t matrix[16]) {
  serialCommands();
  pocket::bluetoothMatrix(matrix);
  const bool f12 = pocket::bluetoothMenu() == 69;
  // A pairing request also opens the menu, or its PIN prompt would never be seen.
  if (pocket::touchPoint().down || f12 || pocket::bluetoothNeedsPasskey()) {
    pocket::displayClear(); menu(); pocket::displayClear(); pocket::bluetoothClear(); memset(matrix, 0xff, 16);
  }
}
uint16_t msxPollJoysticks() { return 0; }
bool msxShouldExit() { return exitRequested; }
void msxSubmitAudio(const int16_t* samples, unsigned count) { if (audioEnabled) pocket::audioSubmit(samples, count); }
void msxReportError(const char* text) { report(text); }

void setup() {
  Serial.begin(115200);
  Serial.println("MSX Pocket ESP32-4848S040");
  pocket::storagePrepare();
  if (!pocket::displayBegin()) { Serial.println("Display failed; serial remains active"); }
  if (pocket::touchBegin()) snprintf(touchStatus, sizeof(touchStatus), "Touch OK");
  pocket::storageBegin();
  pocket::configLoad(config);
  if (config.audio) audioEnabled = pocket::audioBegin();
  pocket::bluetoothBegin();
  // Power on straight into the MSX; the menu appears only if it cannot boot.
  bootRequested = biosReady();
}

void loop() {
  if (!bootRequested) { menu(); }
  if (bootRequested) {
    bootRequested = false; exitRequested = false; running = true;
    pocket::displayClear();
    const char* title[] = {"Booting MSX...", "BIOS and cartridge are user supplied."};
    pocket::displayText("MSX Pocket", title, 2);
    if (!MsxCoreRun(config.bios, config.model, config.ram, config.rom[0] ? config.rom : nullptr)) bootFailed = true;
    running = false; exitRequested = false; pocket::displayClear();
  }
}
