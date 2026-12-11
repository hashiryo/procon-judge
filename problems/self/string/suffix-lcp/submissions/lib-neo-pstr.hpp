#pragma once
// NeoLibrary の neo/base/ds/string/PersistentString.hpp (永続文字列) だけを使い、2 つの接尾辞の LCP を範囲を受ける lcp で書く提出。
// 接尾辞配列や区間最小を自分で持たない書き比べになる。
#include <string>
#include "pj.hpp"
#include "neo/base/ds/string/PersistentString.hpp"

struct Solver {
  PersistentString s;
  explicit Solver(const string &str) : s(str) {}
  int lcp(int i, int j) { return s.lcp(i, s, j); }
};
