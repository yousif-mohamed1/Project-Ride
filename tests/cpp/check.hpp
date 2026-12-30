// The smallest test kit: every *_test.cpp here is a program that ends with `return done();`.
#pragma once

#include <cstdio>

inline int failures = 0;

#define CHECK(condition) \
  ((condition) ? void() : (++failures, void(std::printf("%s:%d: not true: %s\n", __FILE__, __LINE__, #condition))))

// What main() returns: 1 if anything failed.
inline int done() {
  if (failures) std::printf("%d failed\n", failures);
  return failures ? 1 : 0;
}
