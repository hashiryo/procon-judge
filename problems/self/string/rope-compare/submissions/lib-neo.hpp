#pragma once
// NeoLibrary の neo/base/ds/string/PersistentString.hpp (永続文字列) を使う提出。
// コピー＆ペーストは substr と連結で、部分列の大小は範囲を受ける compare で比べる (問いごとに木を切り出さない)。
#include "neo/base/ds/string/PersistentString.hpp"

struct Solver {
  PersistentString s;
  int m;
  explicit Solver(const string &t, int mm) : s(t), m(mm) {}
  void copy_paste(int a, int b, int c) {
    const PersistentString t = s.substr(a, b - a);
    s.insert(c, t);
    s.truncate(m);
    if (PersistentString::pool_empty()) PersistentString::gc(s);
  }
  int compare(int a, int b, int c, int d) {
    return s.compare(a, b - a, s, c, d - c);
  }
};
