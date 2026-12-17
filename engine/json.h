// Tiny JSON reader/writer, enough for the engine's request and reply messages.
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace json {
struct Value {
  enum Type { Null, Bool, Num, Str, Arr, Obj } type = Null;
  double n = 0; bool b = false; std::string s;
  std::vector<Value> a; std::map<std::string, Value> o;
  const Value& operator[](const std::string& k) const { static Value none; auto it = o.find(k); return it == o.end() ? none : it->second; }
  const Value& operator[](size_t i) const { static Value none; return i < a.size() ? a[i] : none; }
  const Value& operator[](int i) const { return (*this)[(size_t)i]; }
  size_t size() const { return a.size(); }
  double num(double def = 0) const { return type == Num ? n : type == Bool ? (b ? 1 : 0) : def; }
  bool truthy() const { return type == Bool ? b : type == Num ? n != 0 : type == Str ? !s.empty() : type == Arr || type == Obj; }
};

struct Parser {
  const char* p; const char* e;
  void ws() { while (p < e && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++; }
  Value val() {
    ws(); Value v; if (p >= e) return v;
    char c = *p;
    if (c == '{') { p++; v.type = Value::Obj; ws(); if (p < e && *p == '}') { p++; return v; }
      for (;;) { ws(); std::string k = str(); ws(); if (p < e && *p == ':') p++; v.o[k] = val(); ws(); if (p < e && *p == ',') { p++; continue; } if (p < e && *p == '}') p++; break; } }
    else if (c == '[') { p++; v.type = Value::Arr; ws(); if (p < e && *p == ']') { p++; return v; }
      for (;;) { v.a.push_back(val()); ws(); if (p < e && *p == ',') { p++; continue; } if (p < e && *p == ']') p++; break; } }
    else if (c == '"') { v.type = Value::Str; v.s = str(); }
    else if (c == 't') { v.type = Value::Bool; v.b = true; p += 4; }
    else if (c == 'f') { v.type = Value::Bool; v.b = false; p += 5; }
    else if (c == 'n') { p += 4; }
    else { char* end; v.n = std::strtod(p, &end); v.type = Value::Num; p = end > p ? end : p + 1; }
    return v;
  }
  std::string str() {
    std::string r; if (p >= e || *p != '"') return r; p++;
    while (p < e && *p != '"') { if (*p == '\\' && p + 1 < e) { p++; char c = *p; r += c == 'n' ? '\n' : c == 't' ? '\t' : c; if (c == 'u') p += 4; } else r += *p; p++; }
    if (p < e) p++; return r;
  }
};
inline Value parse(const std::string& s) { Parser ps{s.data(), s.data() + s.size()}; return ps.val(); }

struct Writer {
  std::string out; std::vector<bool> first;
  void sep() { if (!first.empty()) { if (!first.back()) out += ','; first.back() = false; } }
  Writer& beginObj() { valSep(); out += '{'; first.push_back(true); return *this; }
  Writer& endObj() { out += '}'; first.pop_back(); return *this; }
  Writer& beginArr() { valSep(); out += '['; first.push_back(true); return *this; }
  Writer& endArr() { out += ']'; first.pop_back(); return *this; }
  // a key is followed by exactly one value, which must not add another separator
  Writer& key(const char* k) { sep(); out += '"'; out += k; out += "\":"; pendingKey = true; return *this; }
  Writer& num(double v) { valSep(); char b[32];
    if (!std::isfinite(v)) std::snprintf(b, sizeof b, "0");
    else if (v == std::floor(v) && std::fabs(v) < 1e15) std::snprintf(b, sizeof b, "%.0f", v);
    else std::snprintf(b, sizeof b, "%.6f", v);
    out += b; return *this; }
  Writer& boolean(bool v) { valSep(); out += v ? "true" : "false"; return *this; }
  const std::string& str() const { return out; }
 private:
  bool pendingKey = false;
  void valSep() { if (pendingKey) { pendingKey = false; return; } sep(); }
};
}  // namespace json
