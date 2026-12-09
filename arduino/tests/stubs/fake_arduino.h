// A pretend ESP32 so the real firmware can run on a computer for tests.
// Only what connect_four_flip.ino uses. Not used on the real board.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>
#define IRAM_ATTR
#define INPUT_PULLUP 2
#define FALLING 2
static unsigned long fakeNow = 1000;
inline unsigned long millis() { return fakeNow; }
inline void delay(unsigned long ms) { fakeNow += ms; }
inline void pinMode(int, int) {}
inline int digitalPinToInterrupt(int pin) { return pin; }
typedef void (*IsrWithArg)(void*);
static IsrWithArg fakeIsr[40];
static void* fakeIsrArg[40];
inline void attachInterruptArg(int pin, IsrWithArg f, void* arg, int) { fakeIsr[pin] = f; fakeIsrArg[pin] = arg; }
inline void fakeMagnetPasses(int pin) { fakeIsr[pin](fakeIsrArg[pin]); }

struct FakeSerial {
  std::string input;            // what the "app" typed
  std::string line;             // current output line
  std::vector<std::string> out; // finished output lines
  void begin(long) {}
  int available() { return (int)input.size(); }
  int read() { int c = (unsigned char)input[0]; input.erase(0, 1); return c; }
  void print(const char* s) { line += s; }
  void print(int v) { line += std::to_string(v); }
  void println(const char* s) { line += s; out.push_back(line); line.clear(); }
  void println(int v) { println(std::to_string(v).c_str()); }
};
static FakeSerial Serial;
