#pragma once
// NeoLibrary の neo/base/ds/string/PersistentString.hpp (永続文字列) だけを使い、部分文字列の一致判定を範囲の compare で書く提出。
// ローリングハッシュを自分で持たない書き比べになる。
#include <string>
#include "pj.hpp"
#include "neo/base/ds/string/PersistentString.hpp"

struct Solver {
  PersistentString s;
  explicit Solver(const string &str) : s(str) {}
  bool equal(int a, int b, int len) { return s.compare(a, len, s, b, len) == 0; }
};
