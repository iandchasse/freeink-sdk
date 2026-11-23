#pragma once

#include <string>
#include "Arduino.h"

class String : public std::string {
 public:
  using std::string::string;
  String(const std::string& value) : std::string(value) {}
  bool reserve(unsigned int capacity) {
    std::string::reserve(capacity);
    return true;
  }
  bool concat(const char* text, unsigned int length) {
    append(text, length);
    return true;
  }
  bool endsWith(const char* suffix) const {
    const size_t count = std::char_traits<char>::length(suffix);
    return size() >= count && compare(size() - count, count, suffix) == 0;
  }
};
