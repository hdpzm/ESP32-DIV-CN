#pragma once
#include <map>
#include <string>
class Preferences {
  static std::map<std::string, int>& db() { static std::map<std::string, int> d; return d; }
  std::string ns_;
 public:
  bool begin(const char* ns, bool = false) { ns_ = ns; return true; }
  void end() {}
  uint8_t getUChar(const char* k, uint8_t def = 0) { auto it = db().find(ns_ + k); return it == db().end() ? def : (uint8_t)it->second; }
  size_t putUChar(const char* k, uint8_t v) { db()[ns_ + k] = v; return 1; }
};
