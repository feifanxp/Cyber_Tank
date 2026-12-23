#pragma once

#include <Arduino.h>
#include <Wire.h>

struct Adxl345 {
  uint8_t address = 0x53;
  bool ready = false;

  bool writeRegister(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(address);
    Wire.write(reg);
    Wire.write(value);
    return Wire.endTransmission() == 0;
  }

  bool readRegisters(uint8_t reg, uint8_t* data, size_t count) {
    Wire.beginTransmission(address);
    Wire.write((uint8_t)(reg | 0x80 | (count > 1 ? 0x40 : 0))); // read + multi-byte
    if (Wire.endTransmission(false) != 0) return false;
    size_t received = Wire.requestFrom(address, (uint8_t)count);
    if (received != count) return false;
    for (size_t i = 0; i < count; ++i) data[i] = Wire.read();
    return true;
  }

  bool probe(uint8_t candidate) {
    address = candidate;
    uint8_t id = 0;
    bool ok = readRegisters(0x00, &id, 1);
    Serial.printf("I2C 0x%02X DEVID read=%s value=0x%02X\n", candidate, ok ? "ok" : "failed", id);
    if (!ok || (id != 0xE5 && id != 0xE6)) return false;
    return true;
  }

  bool begin() {
    Wire.begin(5, 6, 100000); // AI-VOX3 JP1/JACK4: IO5=SDA, IO6=SCL
    Wire.setTimeOut(50);
    Serial.println("I2C diagnostic: SDA=GPIO5 SCL=GPIO6 clock=100kHz");
    uint8_t ackCount = 0;
    for (uint8_t candidate = 0x08; candidate <= 0x77; ++candidate) {
      Wire.beginTransmission(candidate);
      uint8_t error = Wire.endTransmission();
      if (error == 0) {
        ++ackCount;
        Serial.printf("I2C ACK at 0x%02X\n", candidate);
      }
    }
    if (!ackCount) Serial.println("I2C scan: no devices acknowledged");
    if (!probe(0x53) && !probe(0x1D)) {
      Serial.println("GY-291 probe failed at I2C 0x53 and 0x1D (check CS=VCC, VCC, GND, SDA=5, SCL=6)");
      return false;
    }
    Serial.printf("GY-291 ADXL345 device found at I2C 0x%02X\n", address);
    if (!writeRegister(0x2C, 0x0A) || // 100 Hz output rate
        !writeRegister(0x31, 0x08) || // full resolution, ±2 g
        !writeRegister(0x2D, 0x08)) return false; // measurement mode
    delay(10);
    ready = true;
    return true;
  }

  bool readAcceleration(int16_t& x, int16_t& y, int16_t& z) {
    if (!ready) return false;
    uint8_t data[6];
    if (!readRegisters(0x32, data, sizeof(data))) return false;
    x = (int16_t)((uint16_t)data[1] << 8 | data[0]);
    y = (int16_t)((uint16_t)data[3] << 8 | data[2]);
    z = (int16_t)((uint16_t)data[5] << 8 | data[4]);
    return true;
  }
};
