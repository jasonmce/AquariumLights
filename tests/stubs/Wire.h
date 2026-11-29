#pragma once
#include <cstdint>
struct TwoWire {
  bool present=true;
  int sda=-1, scl=-1, address=-1;
  void begin(uint8_t a, uint8_t b) { sda=a; scl=b; }
  void beginTransmission(uint8_t value) { address=value; }
  uint8_t endTransmission() { return present ? 0 : 2; }
};
extern TwoWire Wire;
