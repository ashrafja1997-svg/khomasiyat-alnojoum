// بديل صغير لمكتبة Arduino كي نختبر العقل على الكمبيوتر
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
enum { LOW, HIGH, OUTPUT, INPUT_PULLUP };
struct FakeSerial {
  void begin(int) {} int available() { return 0; } int read() { return -1; }
  template <class... A> void printf(const char *f, A... a) { ::printf(f, a...); }
  void print(const char *s) { ::printf("%s", s); } void println(const char *s) { ::printf("%s\n", s); }
};
static FakeSerial Serial;
inline void pinMode(int, int) {} inline void digitalWrite(int, int) {} inline int digitalRead(int) { return HIGH; }
inline void delay(int) {} inline void delayMicroseconds(int) {} inline unsigned long millis() { return 0; }
inline void tone(int, int, int) {} inline long random(long n) { return rand() % n; }
