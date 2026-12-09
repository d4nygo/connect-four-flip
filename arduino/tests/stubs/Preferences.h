#pragma once
#include <map>
#include <string>
static std::map<std::string, int> fakeFlash;   // survives a fake restart
struct Preferences {
  void begin(const char*, bool) {}
  int getInt(const char* k, int d) { return fakeFlash.count(k) ? fakeFlash[k] : d; }
  void putInt(const char* k, int v) { fakeFlash[k] = v; }
};
