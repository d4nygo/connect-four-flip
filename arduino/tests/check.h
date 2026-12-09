// Tiny test helper: CHECK(something true) prints a line if it is false.
#pragma once
#include <cstdio>
static int checksRun = 0, checksFailed = 0;
#define CHECK(cond) do { checksRun++; if (!(cond)) { checksFailed++; \
  std::printf("FAILED line %d: %s\n", __LINE__, #cond); } } while (0)
inline int finish(const char* name) {
  std::printf("%s: %d checks, %d failed\n", name, checksRun, checksFailed);
  return checksFailed == 0 ? 0 : 1;
}
