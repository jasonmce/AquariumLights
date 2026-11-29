#pragma once
#include <cstdint>
#include <cstdio>
#include <string>
using String = std::string;
struct Stream {
  template<class T> void print(const T&) {}
  template<class T> void println(const T&) {}
};
extern Stream Serial;
unsigned long millis();
