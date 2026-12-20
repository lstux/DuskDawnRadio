// Mini-substitut d'Arduino.h pour tester le code sur PC (seulement ce que podcasts.cpp utilise).
#pragma once
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <string>

class String {
 public:
  String() {}
  String(const char *s) : s_(s ? s : "") {}
  String(const std::string &s) : s_(s) {}
  String(char c) : s_(1, c) {}
  unsigned length() const { return s_.size(); }
  bool isEmpty() const { return s_.empty(); }
  const char *c_str() const { return s_.c_str(); }
  char operator[](unsigned i) const { return s_[i]; }
  String &operator+=(char c) { s_ += c; return *this; }
  String &operator+=(const String &o) { s_ += o.s_; return *this; }
  friend String operator+(const String &a, const String &b) { return String(a.s_ + b.s_); }
  friend String operator+(const String &a, const char *b) { return String(a.s_ + b); }
  bool operator==(const String &o) const { return s_ == o.s_; }
  bool operator==(const char *o) const { return s_ == o; }
  bool operator!=(const String &o) const { return s_ != o.s_; }
  int indexOf(char c, unsigned from = 0) const { auto p = s_.find(c, from); return p == std::string::npos ? -1 : (int)p; }
  int indexOf(const String &t, unsigned from = 0) const { auto p = s_.find(t.s_, from); return p == std::string::npos ? -1 : (int)p; }
  String substring(unsigned a, unsigned b) const { return String(s_.substr(a, b - a)); }
  String substring(unsigned a) const { return String(s_.substr(a)); }
  bool startsWith(const char *p) const { return s_.rfind(p, 0) == 0; }
  bool endsWith(const char *p) const { std::string q(p); return s_.size() >= q.size() && s_.compare(s_.size() - q.size(), q.size(), q) == 0; }
  void remove(unsigned i) { s_.erase(i); }
  void remove(unsigned i, unsigned n) { s_.erase(i, n); }
  void reserve(unsigned n) { s_.reserve(n); }
  void trim() {
    size_t a = 0, b = s_.size();
    while (a < b && isspace((unsigned char)s_[a])) a++;
    while (b > a && isspace((unsigned char)s_[b - 1])) b--;
    s_ = s_.substr(a, b - a);
  }

 private:
  std::string s_;
};
