// Stubs minimos do Arduino para testar a logica do CRYPTBOUND no PC.
#pragma once
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <string>
#include <algorithm>

#define PROGMEM

extern unsigned long g_fakeMs;   // relogio falso controlado pelos testes
inline unsigned long millis() { return g_fakeMs; }
inline void delay(unsigned long ms) { g_fakeMs += ms; }

class String {
 public:
  String() {}
  String(const char* s) : s_(s ? s : "") {}
  String(const std::string& s) : s_(s) {}
  bool operator==(const char* o) const { return s_ == o; }
  long toInt() const { return std::strtol(s_.c_str(), nullptr, 10); }
  unsigned int length() const { return (unsigned int)s_.size(); }
  const char* c_str() const { return s_.c_str(); }
 private:
  std::string s_;
};
