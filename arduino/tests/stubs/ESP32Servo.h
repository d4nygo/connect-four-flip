#pragma once
#include <vector>
struct Servo {
  std::vector<int> angles;  // every angle written, for the tests
  void setPeriodHertz(int) {}
  void attach(int, int, int) {}
  void write(int a) { angles.push_back(a); }
};
