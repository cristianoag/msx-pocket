#include "pocket.h"
#include "keyboard.h"
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <stdio.h>
#include <string.h>
#include <vector>

namespace {
using pocket::Device;
using pocket::KeyState;
SemaphoreHandle_t lock;
std::vector<Device> devices;
KeyState keys;
NimBLEClient* client = nullptr;
NimBLEAddress selected;
Device saved = {};
char status[100] = "Bluetooth not initialized";
bool scanning = false, connected = false, ready = false, initialized = false, reconnect = false, connecting = false;
bool manualDisconnect = false;
bool pendingSubscribe = false;
uint32_t retryHidAt = 0;
unsigned hidAttempts = 0;
Device pendingDevice = {};
bool passkeyRequested = false, confirmRequested = false;
uint32_t passkey = 0;
uint32_t retryAt = 0;
unsigned retryCount = 0;
enum Command { None, Scan, StopScan, Connect, Forget, Reconnect, Passkey, Confirm, Reject };
Command command = None;
unsigned commandIndex = 0;
uint32_t commandPasskey = 0;

void message(const char* value) {
  xSemaphoreTake(lock, portMAX_DELAY);
  snprintf(status, sizeof(status), "%s", value);
  xSemaphoreGive(lock);
  Serial.printf("Bluetooth: %s\n", value);
}
void resetKeys() { xSemaphoreTake(lock, portMAX_DELAY); keys.clear(); xSemaphoreGive(lock); }

void save(const Device& device) {
  Preferences prefs;
  if (!prefs.begin("msxbt", false)) { Serial.println("Bluetooth: cannot open NVS for pairing"); return; }
  prefs.putString("address", device.address); prefs.putUChar("type", device.type);
  prefs.putString("name", device.name); prefs.end();
}
void load() {
  Preferences prefs;
  if (!prefs.begin("msxbt", false)) return;
  if (prefs.isKey("address")) prefs.getString("address", saved.address, sizeof(saved.address));
  if (prefs.isKey("name")) prefs.getString("name", saved.name, sizeof(saved.name));
  saved.type = prefs.getUChar("type");
  prefs.end();
}
void erase() {
  Preferences prefs;
  if (prefs.begin("msxbt", false)) { prefs.clear(); prefs.end(); }
  memset(&saved, 0, sizeof(saved));
}
void report(NimBLERemoteCharacteristic*, uint8_t* data, size_t size, bool) {
  if (!pocket::keyboardReport(data, size)) return;
  const uint8_t* bytes = pocket::reportBytes(data, size);
  xSemaphoreTake(lock, portMAX_DELAY);
  keys.report(bytes, 8);
  xSemaphoreGive(lock);
}

class ClientEvents : public NimBLEClientCallbacks {
  void onConnect(NimBLEClient* peer) override {
    xSemaphoreTake(lock, portMAX_DELAY); connected = true; passkeyRequested = confirmRequested = false;
    xSemaphoreGive(lock);
    message("Connected; discovering HID");
    if (peer) selected = peer->getPeerAddress();
  }
  void onDisconnect(NimBLEClient*, int reason) override {
    xSemaphoreTake(lock, portMAX_DELAY); connected = false; ready = false; connecting = false; pendingSubscribe = false; passkeyRequested = confirmRequested = false; xSemaphoreGive(lock);
    resetKeys();
    char text[80]; snprintf(text, sizeof(text), "Disconnected (%d); retrying", reason); message(text);
    retryAt = millis() + 5000; reconnect = !manualDisconnect && saved.address[0] != 0;
  }
  void onConnectFail(NimBLEClient*, int reason) override {
    xSemaphoreTake(lock, portMAX_DELAY); connected = false; ready = false; connecting = false; pendingSubscribe = false; passkeyRequested = confirmRequested = false; xSemaphoreGive(lock);
    resetKeys();
    char text[80]; snprintf(text, sizeof(text), "Connection failed (%d); retrying", reason); message(text);
    retryAt = millis() + 5000; reconnect = !manualDisconnect && saved.address[0] != 0 &&
                                          !strcmp(saved.address, selected.toString().c_str());
  }
  void onPassKeyEntry(NimBLEConnInfo&) override {
    xSemaphoreTake(lock, portMAX_DELAY); passkeyRequested = true; passkey = 0; xSemaphoreGive(lock);
    message("Enter the keyboard's displayed PIN");
  }
  void onConfirmPasskey(NimBLEConnInfo&, uint32_t pin) override {
    xSemaphoreTake(lock, portMAX_DELAY); confirmRequested = true; passkey = pin; xSemaphoreGive(lock);
    message("Compare PIN on keyboard and touch YES");
  }
  void onAuthenticationComplete(NimBLEConnInfo& info) override {
    if (info.isEncrypted()) message("Pairing secured");
    else message("Pairing not encrypted; retry if HID fails");
  }
} clientEvents;

class ScanEvents : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice* advertised) override {
    if (!advertised || !advertised->isConnectable()) return;
    const std::string name = advertised->getName();
    const bool hid = advertised->isAdvertisingService(NimBLEUUID(uint16_t(0x1812)));
    if (!hid && !pocket::isKeyboardName(name.c_str())) return;
    Device device = {};
    snprintf(device.name, sizeof(device.name), "%s", name.empty() ? "HID device" : name.c_str());
    snprintf(device.address, sizeof(device.address), "%s", advertised->getAddress().toString().c_str());
    device.type = advertised->getAddress().getType(); device.rssi = advertised->getRSSI();
    xSemaphoreTake(lock, portMAX_DELAY);
    bool found = false;
    for (Device& current : devices) if (!strcmp(current.address, device.address)) { current = device; found = true; break; }
    if (!found && devices.size() < 12) devices.push_back(device);
    xSemaphoreGive(lock);
  }
  void onScanEnd(const NimBLEScanResults&, int) override {
    xSemaphoreTake(lock, portMAX_DELAY); scanning = false; xSemaphoreGive(lock);
    message("Scan finished; select a keyboard");
  }
} scanEvents;

bool subscribe(NimBLERemoteService* service, const char* uuid) {
  if (!service) return false;
  NimBLERemoteCharacteristic* characteristic = service->getCharacteristic(uuid);
  if (!characteristic || (!characteristic->canNotify() && !characteristic->canIndicate())) return false;
  return characteristic->subscribe(characteristic->canNotify(), report);
}
bool setupHid(const Device& device) {
  if (!client || !client->isConnected()) return false;
  NimBLERemoteService* service = client->getService("1812");
  if (!service) return false;
  const bool boot = subscribe(service, "2a4d");
  if (!boot && !subscribe(service, "2a22")) return false;
  if (boot) subscribe(service, "2a22");
  auto* protocol = service->getCharacteristic("2a4e");
  if (protocol && protocol->canWrite()) { uint8_t mode = 1; protocol->writeValue(&mode, 1, true); }
  saved = device; save(device); retryCount = 0; reconnect = true; ready = true; pendingSubscribe = false;
  message("Keyboard ready");
  return true;
}
void disconnect() {
  manualDisconnect = true;
  if (client && client->isConnected()) client->disconnect();
  connected = false; ready = false; pendingSubscribe = false; resetKeys();
}
void connect(const Device& device) {
  if (!device.address[0]) { message("No keyboard selected"); return; }
  if (scanning) { NimBLEDevice::getScan()->stop(); scanning = false; }
  if (client && client->isConnected()) disconnect();
  if (client) { NimBLEDevice::deleteClient(client); client = nullptr; }
  manualDisconnect = false;
  client = NimBLEDevice::createClient();
  if (!client) { message("Cannot allocate BLE client"); return; }
  client->setSelfDelete(false, false);
  client->setClientCallbacks(&clientEvents, false);
  client->setConnectTimeout(8000);
  selected = NimBLEAddress(std::string(device.address), device.type);
  connecting = true; message("Connecting; wake keyboard if needed");
  if (!client->connect(selected, true, false, true)) {
    connecting = false; message("Keyboard unreachable; tap to retry"); retryAt = millis() + 5000;
    reconnect = saved.address[0] && !strcmp(saved.address, device.address); return;
  }
  connecting = false;
  NimBLERemoteService* service = client->getService("1812");
  if (!service) { message("No BLE HID service; choose a keyboard"); disconnect(); return; }
  if (!setupHid(device)) {
    if (client->secureConnection(true)) message("Pairing requested; enter PIN if prompted");
    else message("HID waiting for pairing; enter PIN if prompted");
    pendingDevice = device; pendingSubscribe = true; hidAttempts = 0; retryHidAt = millis() + 2000;
  }
}

void task(void*) {
  for (;;) {
    Command current = None;
    xSemaphoreTake(lock, portMAX_DELAY); current = command; command = None; xSemaphoreGive(lock);
    if (current == Scan) {
      reconnect = false;
      if (client && client->isConnected()) disconnect();
      xSemaphoreTake(lock, portMAX_DELAY); devices.clear(); scanning = true; xSemaphoreGive(lock);
      message("Scanning for keyboards (8 seconds)");
      if (!NimBLEDevice::getScan()->start(8000, false, true)) {
        xSemaphoreTake(lock, portMAX_DELAY); scanning = false; xSemaphoreGive(lock); message("Scan failed; retry");
      }
    } else if (current == StopScan) {
      NimBLEDevice::getScan()->stop(); scanning = false; message("Scan stopped");
    } else if (current == Connect) {
      Device device = {};
      xSemaphoreTake(lock, portMAX_DELAY);
      if (commandIndex < devices.size()) device = devices[commandIndex];
      xSemaphoreGive(lock);
      reconnect = false; connect(device);
    } else if (current == Forget) {
      reconnect = false; disconnect();
      if (saved.address[0]) NimBLEDevice::deleteBond(NimBLEAddress(std::string(saved.address), saved.type));
      erase(); message("Keyboard forgotten; scan to pair again");
    } else if (current == Reconnect && saved.address[0]) {
      connect(saved);
    } else if ((current == Passkey || current == Confirm || current == Reject) && client) {
      NimBLEConnInfo info = client->getConnInfo();
      if (current == Passkey) NimBLEDevice::injectPassKey(info, commandPasskey);
      else NimBLEDevice::injectConfirmPasskey(info, current == Confirm);
      xSemaphoreTake(lock, portMAX_DELAY); passkeyRequested = confirmRequested = false; xSemaphoreGive(lock);
    }
    if (pendingSubscribe && millis() >= retryHidAt) {
      retryHidAt = millis() + 2000;
      if (!setupHid(pendingDevice) && ++hidAttempts >= 8) {
        pendingSubscribe = false; message("HID report not readable; pair again"); disconnect();
      }
    }
    if (reconnect && !connected && !connecting && !scanning && saved.address[0] && millis() >= retryAt) {
      retryAt = millis() + 10000;
      if (++retryCount <= 12) connect(saved);
      else { reconnect = false; message("Keyboard offline; scan or reconnect"); }
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}
}

namespace pocket {
bool bluetoothBegin() {
  if (initialized) return true;
  lock = xSemaphoreCreateMutex();
  if (!lock || !NimBLEDevice::init("MSX Pocket")) { message("NimBLE initialization failed"); return false; }
  NimBLEDevice::setSecurityAuth(true, true, true);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_KEYBOARD_DISPLAY);
  NimBLEDevice::setSecurityInitKey(BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID);
  NimBLEDevice::setSecurityRespKey(BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID);
  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setScanCallbacks(&scanEvents, false); scan->setActiveScan(true);
  scan->setInterval(80); scan->setWindow(40); scan->setMaxResults(20);
  load(); initialized = true;
  if (xTaskCreatePinnedToCore(task, "msx-bluetooth", 8192, nullptr, 2, nullptr, 0) != pdPASS) {
    message("Cannot start Bluetooth task"); return false;
  }
  if (saved.address[0]) { reconnect = true; retryAt = millis() + 1000; message("Saved keyboard; reconnecting"); }
  else message("Tap Scan to pair a Bluetooth keyboard");
  return true;
}
void bluetoothScan() { xSemaphoreTake(lock, portMAX_DELAY); command = Scan; xSemaphoreGive(lock); }
void bluetoothStop() { xSemaphoreTake(lock, portMAX_DELAY); command = StopScan; xSemaphoreGive(lock); }
void bluetoothConnect(unsigned index) { xSemaphoreTake(lock, portMAX_DELAY); commandIndex = index; command = Connect; xSemaphoreGive(lock); }
void bluetoothForget() { xSemaphoreTake(lock, portMAX_DELAY); command = Forget; xSemaphoreGive(lock); }
void bluetoothReconnect() { xSemaphoreTake(lock, portMAX_DELAY); retryCount = 0; command = Reconnect; xSemaphoreGive(lock); }
bool bluetoothConnected() { xSemaphoreTake(lock, portMAX_DELAY); bool value = ready; xSemaphoreGive(lock); return value; }
bool bluetoothScanning() { xSemaphoreTake(lock, portMAX_DELAY); bool value = scanning; xSemaphoreGive(lock); return value; }
const char* bluetoothStatus() { static char copy[100]; xSemaphoreTake(lock, portMAX_DELAY); snprintf(copy, sizeof(copy), "%s", status); xSemaphoreGive(lock); return copy; }
unsigned bluetoothCount() { xSemaphoreTake(lock, portMAX_DELAY); unsigned value = devices.size(); xSemaphoreGive(lock); return value; }
bool bluetoothDevice(unsigned index, Device& device) { xSemaphoreTake(lock, portMAX_DELAY); bool ok = index < devices.size(); if (ok) device = devices[index]; xSemaphoreGive(lock); return ok; }
void bluetoothMatrix(uint8_t matrix[16]) { xSemaphoreTake(lock, portMAX_DELAY); memcpy(matrix, keys.matrix, 16); xSemaphoreGive(lock); }
uint8_t bluetoothMenu() { xSemaphoreTake(lock, portMAX_DELAY); uint8_t key = keys.takeMenu(); xSemaphoreGive(lock); return key; }
void bluetoothClear() { xSemaphoreTake(lock, portMAX_DELAY); keys.menu = 0; xSemaphoreGive(lock); }
void bluetoothPasskey(uint32_t key) { xSemaphoreTake(lock, portMAX_DELAY); commandPasskey = key; command = Passkey; xSemaphoreGive(lock); }
void bluetoothConfirm(bool accept) { xSemaphoreTake(lock, portMAX_DELAY); command = accept ? Confirm : Reject; xSemaphoreGive(lock); }
bool bluetoothNeedsPasskey() { xSemaphoreTake(lock, portMAX_DELAY); bool value = passkeyRequested || confirmRequested; xSemaphoreGive(lock); return value; }
bool bluetoothHasSaved() { xSemaphoreTake(lock, portMAX_DELAY); bool value = saved.address[0] != 0; xSemaphoreGive(lock); return value; }
uint32_t bluetoothPasskeyValue() { xSemaphoreTake(lock, portMAX_DELAY); uint32_t value = passkey; xSemaphoreGive(lock); return value; }
bool bluetoothConfirmRequested() { xSemaphoreTake(lock, portMAX_DELAY); bool value = confirmRequested; xSemaphoreGive(lock); return value; }
}
