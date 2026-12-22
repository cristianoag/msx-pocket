#include "pocket.h"
#include <Arduino.h>
#include <Wire.h>

namespace {
TwoWire touchWire(1);
uint8_t address = 0;
bool wasDown = false;
bool readRegister(uint16_t reg, uint8_t* data, size_t size) {
  touchWire.beginTransmission(address); touchWire.write(reg >> 8); touchWire.write(reg & 255);
  if (touchWire.endTransmission(false) != 0) return false;
  if (touchWire.requestFrom(address, static_cast<uint8_t>(size)) != static_cast<int>(size)) return false;
  for (size_t i = 0; i < size; ++i) data[i] = touchWire.read();
  return true;
}
bool write(uint16_t reg, uint8_t value) {
  touchWire.beginTransmission(address); touchWire.write(reg >> 8); touchWire.write(reg & 255);
  touchWire.write(value); return touchWire.endTransmission() == 0;
}
}

namespace pocket {
bool touchBegin() {
  if (!touchWire.begin(19, 45, 400000)) return false;
  touchWire.setTimeOut(30);
  for (uint8_t candidate : {0x5d, 0x14}) {
    address = candidate; uint8_t id[4];
    if (readRegister(0x8140, id, 4)) {
      Serial.printf("Touch: GT911 at 0x%02x, product %02x%02x%02x%02x\n", address, id[0], id[1], id[2], id[3]);
      return true;
    }
  }
  address = 0;
  Serial.println("Touch: GT911 not found at 0x5d or 0x14");
  return false;
}

Point touchPoint() {
  Point point = {0, 0, false};
  if (!address) return point;
  uint8_t status = 0;
  if (!readRegister(0x814e, &status, 1)) return point;
  if (!(status & 0x80)) return point;
  const unsigned count = status & 0x0f;
  if (count && count <= 5) {
    uint8_t data[6];
    if (readRegister(0x814f, data, sizeof(data))) {
      point.x = data[1] | (data[2] << 8);
      point.y = data[3] | (data[4] << 8);
      if (point.x >= 480) point.x = 479;
      if (point.y >= 480) point.y = 479;
      point.down = true;
    }
  }
  write(0x814e, 0);
  const bool edge = point.down && !wasDown;
  wasDown = point.down;
  if (!edge) point.down = false;
  return point;
}
}
