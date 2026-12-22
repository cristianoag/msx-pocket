#include "pocket.h"
#include "keyboard.h"
#include "bluetooth.h"
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <stdio.h>
#include <string.h>
#include <vector>
#include <stdlib.h>

namespace {
using pocket::Device;
using pocket::KeyState;
SemaphoreHandle_t lock;
std::vector<Device> devices;
KeyState keys;
NimBLEClient* client = nullptr;
NimBLEAddress selected;
Device saved = {};
Device connectingDevice = {};
char status[100] = "Bluetooth not initialized";
bool scanning = false, connected = false, ready = false, initialized = false, reconnect = false, connecting = false;
bool manualDisconnect = false;
bool securing = false;
uint32_t secureStarted = 0;
Device pendingDevice = {};
volatile bool reportSeen = false;
bool passkeyRequested = false, confirmRequested = false;
uint32_t passkey = 0;
uint32_t retryAt = 0;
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
void remember(const Device& device) {
  if (!device.address[0]) return;
  xSemaphoreTake(lock, portMAX_DELAY);
  const bool changed = strcmp(saved.address, device.address) || strcmp(saved.name, device.name) || saved.type != device.type;
  if (changed) saved = device;
  xSemaphoreGive(lock);
  if (changed) save(device);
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
  if (!reportSeen) {
    reportSeen = true;
    Serial.printf("Bluetooth HID: receiving key reports (%u bytes)\n", static_cast<unsigned>(size));
  }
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
    xSemaphoreTake(lock, portMAX_DELAY); connected = false; ready = false; connecting = false; securing = false; passkeyRequested = confirmRequested = false; xSemaphoreGive(lock);
    resetKeys();
    retryAt = millis() + 5000; reconnect = !manualDisconnect && saved.address[0] != 0;
    char text[100];
    if (reason == BLE_HS_HCI_ERR(BLE_ERR_REM_USER_CONN_TERM))
      snprintf(text, sizeof(text), "Keyboard ended link; use pairing mode");
    else snprintf(text, sizeof(text), "Disconnected (%d); %s", reason, reconnect ? "retrying" : "select keyboard to retry");
    message(text);
  }
  void onConnectFail(NimBLEClient*, int reason) override {
    xSemaphoreTake(lock, portMAX_DELAY); connected = false; ready = false; connecting = false; securing = false; passkeyRequested = confirmRequested = false; xSemaphoreGive(lock);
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
    if (info.isEncrypted()) {
      Device device = connectingDevice;
      const NimBLEAddress identity = info.getIdAddress();
      Serial.printf("Bluetooth: identity %s type %u, connected as %s\n", identity.toString().c_str(),
                    identity.getType(), connectingDevice.address);
      if (!identity.isNull()) {
        snprintf(device.address, sizeof(device.address), "%s", identity.toString().c_str());
        device.type = identity.getType();
      }
      remember(device);
      reconnect = true;
      message("Link encrypted");
    } else message("Link not encrypted; pair again");
  }
} clientEvents;

class ScanEvents : public NimBLEScanCallbacks {
  void insert(const Device& device) {
    uint8_t ranks[32];
    for (unsigned i = 0; i < devices.size(); ++i) ranks[i] = devices[i].kind;
    const unsigned position = pocket::candidatePosition(ranks, devices.size(), device.kind);
    devices.insert(devices.begin() + position, device);
  }
  void record(const NimBLEAdvertisedDevice* advertised) {
    if (!advertised) return;
#if CONFIG_BT_NIMBLE_EXT_ADV
    const bool connectable = advertised->isLegacyAdvertisement() ?
      pocket::legacyConnectable(advertised->getAdvType()) : advertised->isConnectable();
#else
    const bool connectable = pocket::legacyConnectable(advertised->getAdvType());
#endif
    if (!connectable) return;
    std::string name = advertised->getName();
    if (name.empty()) name = advertised->getPayloadByType(BLE_HS_ADV_TYPE_INCOMP_NAME);
    const bool hid = advertised->isAdvertisingService(NimBLEUUID(uint16_t(0x1812)));
    const unsigned rank = pocket::candidateRank(hid, advertised->getAppearance(), name.c_str());
    Device device = {};
    snprintf(device.address, sizeof(device.address), "%s", advertised->getAddress().toString().c_str());
    if (name.empty()) snprintf(device.name, sizeof(device.name), "%s%s", hid ? "HID " : "BLE ", device.address);
    else snprintf(device.name, sizeof(device.name), "%s", name.c_str());
    device.type = advertised->getAddress().getType(); device.rssi = advertised->getRSSI();
    device.kind = rank;
    xSemaphoreTake(lock, portMAX_DELAY);
    bool found = false;
    for (unsigned i = 0; i < devices.size(); ++i) {
      Device& current = devices[i];
      if (strcmp(current.address, device.address)) continue;
      if (name.empty() && current.kind > device.kind) snprintf(device.name, sizeof(device.name), "%s", current.name);
      if (current.kind > device.kind) device.kind = current.kind;
      const bool changed = strcmp(current.name, device.name) || current.kind != device.kind;
      if (changed) Serial.printf("Bluetooth scan: %s | %s | %d dBm | %s\n",
                                 device.name, device.address, device.rssi, device.kind == 3 ? "HID/keyboard" : "BLE");
      if (device.kind > current.kind) { devices.erase(devices.begin() + i); insert(device); }
      else current = device;
      found = true; break;
    }
    if (!found) {
      if (devices.size() >= 32) {
        uint8_t ranks[32];
        for (unsigned i = 0; i < devices.size(); ++i) ranks[i] = devices[i].kind;
        const int index = pocket::candidateReplacement(ranks, devices.size(), rank);
        if (index >= 0) { devices.erase(devices.begin() + index); insert(device); }
      } else insert(device);
      Serial.printf("Bluetooth scan: %s | %s | %d dBm | %s\n",
                    device.name, device.address, device.rssi, device.kind == 3 ? "HID/keyboard" : "BLE");
    }
    xSemaphoreGive(lock);
  }
  void onDiscovered(const NimBLEAdvertisedDevice* advertised) override { record(advertised); }
  void onResult(const NimBLEAdvertisedDevice* advertised) override { record(advertised); }
  void onScanEnd(const NimBLEScanResults&, int) override {
    xSemaphoreTake(lock, portMAX_DELAY); scanning = false;
    const unsigned count = devices.size();
    const bool active = connecting || connected;
    xSemaphoreGive(lock);
    if (active) return;
    char text[80];
    snprintf(text, sizeof(text), "Scan done: %u BLE device(s)", count);
    message(text);
  }
} scanEvents;

bool setupHid(const Device& device) {
  if (!client || !client->isConnected()) return false;
  NimBLERemoteService* service = client->getService("1812");
  if (!service) return false;
  const NimBLEUUID bootInput(uint16_t(0x2a22)), reportInput(uint16_t(0x2a4d)), protocolMode(uint16_t(0x2a4e));
  // A keyboard has several 2A4D reports (keys, media, LEDs), so inspect them all.
  const auto& characteristics = service->getCharacteristics(true);
  NimBLERemoteCharacteristic* mode = nullptr;
  bool boot = false;
  for (auto* item : characteristics) {
    if (item->getUUID() == protocolMode) mode = item;
    if (item->getUUID() == bootInput && item->canNotify()) boot = true;
  }
  // Boot reports have a fixed 8-byte layout; without one, stay in report protocol.
  if (mode) {
    const uint8_t value = boot ? 0 : 1;
    const bool ok = mode->writeValue(&value, 1, mode->canWrite());
    Serial.printf("Bluetooth HID: protocol %u %s\n", value, ok ? "OK" : "failed");
  }
  unsigned subscribed = 0;
  for (auto* item : characteristics) {
    if (item->getUUID() != bootInput && item->getUUID() != reportInput) continue;
    if (!item->canNotify() && !item->canIndicate()) continue;
    const bool ok = item->subscribe(item->canNotify(), report);
    Serial.printf("Bluetooth HID: %s handle %u subscribe %s\n", item->getUUID().toString().c_str(),
                  item->getHandle(), ok ? "OK" : "failed");
    if (ok) ++subscribed;
  }
  if (!subscribed) return false;
  remember(device); reconnect = true; ready = true;
  message("Keyboard ready");
  return true;
}
void disconnect() {
  manualDisconnect = true;
  if (client && client->isConnected()) client->disconnect();
  connected = false; ready = false; securing = false; resetKeys();
}
void connect(const Device& device) {
  if (!device.address[0]) { message("No keyboard selected"); return; }
  connectingDevice = device;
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
  connecting = true; message("Connecting; press a key to wake it");
  if (!client->connect(selected, true, false, true)) {
    connecting = false; message("Waiting for keyboard; press a key"); retryAt = millis() + 2000;
    reconnect = saved.address[0] && !strcmp(saved.address, device.address); return;
  }
  connecting = false;
  pendingDevice = device; securing = true; secureStarted = millis(); reportSeen = false;
  // Keyboards only send keystrokes over an encrypted link, also when already bonded.
  if (client->secureConnection(true)) message("Securing link; enter PIN if prompted");
  else message("Security request failed");
}

void task(void*) {
  for (;;) {
    Command current = None;
    xSemaphoreTake(lock, portMAX_DELAY); current = command; command = None; xSemaphoreGive(lock);
    if (current == Scan) {
      reconnect = false;
      if (client && client->isConnected()) disconnect();
      xSemaphoreTake(lock, portMAX_DELAY); devices.clear(); scanning = true; xSemaphoreGive(lock);
      message("Pair keyboard; scanning 15 seconds");
      if (!NimBLEDevice::getScan()->start(15000, false, true)) {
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
    if (securing && client && client->isConnected()) {
      if (client->getConnInfo().isEncrypted()) {
        securing = false;
        if (!setupHid(pendingDevice)) { message("No keyboard reports; choose another"); client->disconnect(); }
      } else if (millis() - secureStarted > 45000) {
        securing = false; message("Security timed out; pair again"); client->disconnect();
      }
    }
    if (reconnect && !connected && !connecting && !scanning && saved.address[0] &&
        static_cast<int32_t>(millis() - retryAt) >= 0) {
      retryAt = millis() + 10000;
      connect(saved);
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}
}

namespace pocket {
// A pending reconnect blocks the Bluetooth task; a user action must not wait for it.
static void post(Command next) {
  xSemaphoreTake(lock, portMAX_DELAY);
  command = next;
  if (connecting && client) client->cancelConnect();
  xSemaphoreGive(lock);
}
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
  scan->setInterval(80); scan->setWindow(80); scan->setMaxResults(0xff);
  load(); initialized = true;
  if (xTaskCreatePinnedToCore(task, "msx-bluetooth", 8192, nullptr, 2, nullptr, 0) != pdPASS) {
    message("Cannot start Bluetooth task"); return false;
  }
  if (saved.address[0]) { reconnect = true; retryAt = millis() + 1000; message("Saved keyboard; reconnecting"); }
  else message("Tap Scan to pair a Bluetooth keyboard");
  return true;
}
void bluetoothScan() { post(Scan); }
void bluetoothStop() { post(StopScan); }
void bluetoothConnect(unsigned index) {
  xSemaphoreTake(lock, portMAX_DELAY); commandIndex = index; xSemaphoreGive(lock);
  post(Connect);
}
void bluetoothForget() { post(Forget); }
void bluetoothReconnect() { post(Reconnect); }
void bluetoothCommand(const char* value) {
  if (!value) return;
  if (!strcmp(value, "bt scan")) { bluetoothScan(); return; }
  if (!strcmp(value, "bt forget")) { bluetoothForget(); return; }
  if (!strcmp(value, "bt status")) {
    const bool linked = client && client->isConnected();
    Serial.printf("Bluetooth: saved=%s linked=%d encrypted=%d ready=%d reports=%d\n",
                  saved.address[0] ? saved.address : "none", linked,
                  linked && client->getConnInfo().isEncrypted(), bluetoothConnected(), reportSeen);
    return;
  }
  if (!strcmp(value, "bt devices")) {
    xSemaphoreTake(lock, portMAX_DELAY);
    Serial.printf("Bluetooth: %u device(s)\n", static_cast<unsigned>(devices.size()));
    for (unsigned i = 0; i < devices.size(); ++i)
      Serial.printf("%u: %s | %s | %d dBm\n", i + 1, devices[i].name, devices[i].address, devices[i].rssi);
    xSemaphoreGive(lock);
    return;
  }
  if (!strncmp(value, "bt connect ", 11)) {
    char* end = nullptr;
    const long index = strtol(value + 11, &end, 10);
    if (end && !*end && index > 0 && index <= 32) bluetoothConnect(static_cast<unsigned>(index - 1));
    else Serial.println("Bluetooth: use bt connect <1-based index>");
    return;
  }
  Serial.println("Bluetooth: commands: bt scan | bt devices | bt connect <number> | bt status | bt forget");
}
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
