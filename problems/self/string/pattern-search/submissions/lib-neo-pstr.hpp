#pragma once
// NeoLibrary の neo/base/ds/string/PersistentString.hpp (永続文字列) だけを使い、位置ごとの lcp でパターンの出現位置を求める提出。
// 特化したアルゴリズム (KMP、Z) を使わない書き比べになる。
#include <string>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/string/PersistentString.hpp"

struct Solver {
  const string &t, &p;
  PersistentString tp;
  vector<int> pos;
  Solver(const string &tt, const string &pp) : t(tt), p(pp), tp(tt) {}
  void run() {
    const int n = (int)t.size(), m = (int)p.size();
    const PersistentString pp(p);
    for (int i = 0; i + m <= n; ++i)
      if (tp.lcp(i, pp, 0) == m) pos.push_back(i);
  }
  const vector<int> &answer() const { return pos; }
};
