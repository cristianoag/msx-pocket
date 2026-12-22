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
char errorText[512] = {};
char touchStatus[70] = "Touch unavailable";
char sdStatus[70] = "SD unavailable";
char romNames[20][64] = {};
unsigned romCount = 0, romPage = 0;
unsigned bluetoothPage = 0;
int selected = 0;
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
void serialCommands() {
  static char line[64];
  static unsigned length = 0;
  while (Serial.available()) {
    const char c = static_cast<char>(Serial.read());
    if (c == '\r' || c == '\n') {
      if (length) { line[length] = 0; pocket::bluetoothCommand(line); length = 0; }
    } else if (length + 1 < sizeof(line)) line[length++] = c;
    else length = 0;
  }
}
int hit(const pocket::Point& point) {
  if (!point.down || point.x < 24 || point.x > 456 || point.y < 102 || point.y >= 424) return -1;
  return (point.y - 102) / 46;
}
void refresh() {
  const char* lines[7] = {};
  unsigned count = 0;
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
    snprintf(audio, sizeof(audio), "Audio: %s (relay conflict)", audioEnabled ? "ON" : "OFF");
    snprintf(storage, sizeof(storage), "%s | %s", sdStatus, touchStatus);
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
    title = "Cartridge browser"; static char items[6][70];
    lines[0] = "Eject cartridge"; count = 1;
    for (unsigned i = 0; i < 5 && romPage * 5 + i < romCount; ++i) {
      snprintf(items[i], 70, "%s", romNames[romPage * 5 + i]); lines[count++] = items[i];
    }
    if ((romPage + 1) * 5 < romCount) lines[count++] = "Next page";
    if (romPage) lines[count++] = "Previous page";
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
  if (selected < 0) selected = static_cast<int>(count) - 1;
  if (selected >= static_cast<int>(count)) selected = 0;
  pocket::displayMenu(title, status, lines, count, selected);
}
void choose(int index) {
  if (index < 0) return;
  selected = index;
  if (page == Home) {
    switch (index) {
      case 0:
        if (running) return;
        if (!biosReady()) { report("Missing BIOS. Copy your own BIOS into the selected SD directory."); return; }
        bootRequested = true; return;
      case 1: page = Bluetooth; selected = 0; break;
      case 2: page = Bios; selected = 0; break;
      case 3: page = Roms; romPage = 0; selected = 0; pocket::storageList("/sdcard/msx/roms", romNames, 20, romCount); break;
      case 4: page = Model; selected = 0; break;
      case 5: if (audioEnabled) { pocket::audioStop(); audioEnabled = false; } else audioEnabled = pocket::audioBegin(); break;
      case 6:
        if (running) exitRequested = true;
        else if (!pocket::storageReady() && pocket::storageBegin()) snprintf(sdStatus, sizeof(sdStatus), "SD OK");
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
    snprintf(config.bios, sizeof(config.bios), "%s", paths[index]); pocket::configSave(config); page = Home; selected = 2;
  } else if (page == Roms) {
    if (index == 0) { config.rom[0] = 0; pocket::configSave(config); page = Home; selected = 3; }
    else if (index <= 5 && romPage * 5 + index - 1 < romCount) {
      snprintf(config.rom, sizeof(config.rom), "/sdcard/msx/roms/%s", romNames[romPage * 5 + index - 1]); pocket::configSave(config); page = Home; selected = 3;
    } else if ((romPage + 1) * 5 < romCount && index == 1 + (romCount - romPage * 5 < 5 ? romCount - romPage * 5 : 5)) ++romPage;
    else if (romPage && index == 1 + (romCount - romPage * 5 < 5 ? romCount - romPage * 5 : 5) + ((romPage + 1) * 5 < romCount ? 1 : 0)) --romPage;
  } else if (page == Model) {
    if (index < 3) { config.model = index; config.ram = index == 2 ? 32 : index == 1 ? 8 : 4; pocket::configSave(config); page = Home; selected = 4; }
    if (index == 3) { page = Ram; selected = 0; }
    if (index == 4) { page = Home; selected = 4; }
  } else if (page == Ram) {
    if (index < 4) { config.ram = 4 << index; pocket::configSave(config); page = Home; selected = 4; }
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
  while (true) {
    serialCommands();
    if (dirty || millis() - last > 500) { refresh(); dirty = false; last = millis(); }
    if (errorText[0]) {
      pocket::displayError(errorText);
      delay(200);
      while (!pocket::touchPoint().down && !pocket::bluetoothMenu()) delay(20);
      errorText[0] = 0; dirty = true; continue;
    }
    if (bootRequested || exitRequested) return;
    pocket::Point point = pocket::touchPoint();
    if (point.down) {
      if (point.x >= 420 && point.y <= 80) { if (page != Home) { page = Home; selected = 0; dirty = true; } else if (running) return; }
      else if (page == Passkey && !pocket::bluetoothConfirmRequested() && point.y >= 148 && point.y < 186) {
        int digit = (point.x - 34) / 42;
        if (digit >= 0 && digit < 10 && passDigits < 6) { passValue = passValue * 10 + ((digit + 1) % 10); ++passDigits; dirty = true; }
      } else { int index = hit(point); if (index >= 0) { choose(index); dirty = true; if (running && page == Home && index == 0) return; } }
    }
    const uint8_t key = pocket::bluetoothMenu();
    if (key) {
      if (key == 69) { if (running) return; }
      else if (key == 41) { if (page != Home) { page = Home; selected = 0; dirty = true; } else if (running) return; }
      else if (key == 81) { ++selected; dirty = true; }
      else if (key == 82) { --selected; dirty = true; }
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
  pocket::displayFrame(pixels, width, height, palette, stride);
}
void msxPollKeyboard(uint8_t matrix[16]) {
  serialCommands();
  pocket::bluetoothMatrix(matrix);
  if (pocket::bluetoothMenu() == 69) {
    pocket::bluetoothClear(); pocket::displayClear(); menu();
    pocket::displayClear(); pocket::bluetoothClear(); memset(matrix, 0xff, 16);
  }
  const pocket::Point point = pocket::touchPoint();
  if (point.down && (point.y >= 430 || point.y < 50)) {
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
  if (!pocket::displayBegin()) { Serial.println("Display failed; serial remains active"); }
  if (pocket::touchBegin()) snprintf(touchStatus, sizeof(touchStatus), "Touch OK");
  if (pocket::storageBegin()) snprintf(sdStatus, sizeof(sdStatus), "SD OK");
  pocket::configLoad(config);
  pocket::bluetoothBegin();
}

void loop() {
  if (!bootRequested) { menu(); }
  if (bootRequested) {
    bootRequested = false; exitRequested = false; running = true;
    pocket::displayClear();
    const char* title[] = {"Booting MSX...", "BIOS and cartridge are user supplied."};
    pocket::displayText("MSX Pocket", title, 2);
    MsxCoreRun(config.bios, config.model, config.ram, config.rom[0] ? config.rom : nullptr);
    running = false; exitRequested = false; pocket::displayClear();
  }
}
