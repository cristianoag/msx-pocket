#pragma once
#include <stdint.h>
#include <stddef.h>
#include <vector>
#include "browser.h"

namespace pocket {
struct Device { char name[40]; char address[18]; uint8_t type; int8_t rssi; uint8_t kind; };
struct Point { int x; int y; bool down; };
struct Config { int model = 0; int ram = 4; bool audio = true; char bios[64] = "/sdcard/msx/bios"; char rom[256] = {}; };

bool displayBegin();
void displayMenu(const char* title, const char* status, const char* const* lines, unsigned count, int selected,
                 const char* footer);
void displayText(const char* title, const char* const* lines, unsigned count);
void displayError(const char* text);
void displayFrame(const uint8_t* pixels, int width, int height, const uint32_t* palette, int stride);
void displayClear();
bool touchBegin();
Point touchPoint();
void storagePrepare();
bool storageBegin();
bool storageRemount();
bool storageReady();
// Lists folders and cartridge images; false if the folder cannot be opened.
bool storageList(const char* directory, std::vector<Entry>& entries);
bool storageFile(const char* path);
bool bluetoothBegin();
void bluetoothScan();
void bluetoothStop();
void bluetoothConnect(unsigned index);
void bluetoothForget();
void bluetoothReconnect();
void bluetoothCommand(const char* command);
bool bluetoothConnected();
bool bluetoothScanning();
const char* bluetoothStatus();
unsigned bluetoothCount();
bool bluetoothDevice(unsigned index, Device& device);
void bluetoothMatrix(uint8_t matrix[16]);
uint8_t bluetoothMenu();
void bluetoothClear();
void bluetoothPasskey(uint32_t key);
void bluetoothConfirm(bool accept);
bool bluetoothNeedsPasskey();
bool bluetoothHasSaved();
uint32_t bluetoothPasskeyValue();
bool bluetoothConfirmRequested();
bool audioBegin();
void audioSubmit(const int16_t* data, unsigned count);
void audioStop();
void configLoad(Config& config);
void configSave(const Config& config);
}
