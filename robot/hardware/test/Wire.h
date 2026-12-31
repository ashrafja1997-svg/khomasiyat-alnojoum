#pragma once
struct FakeWire {
  void begin(int, int) {} void setClock(int) {} void beginTransmission(int) {} void write(uint8_t) {}
  void write(const uint8_t *, int) {} void endTransmission() {}
};
static FakeWire Wire;
