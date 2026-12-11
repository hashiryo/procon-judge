#pragma once
// NeoLibrary の neo/base/ds/string/PersistentString.hpp (永続文字列) だけを使い、Z 配列を素直に求める提出。
// z[i] = lcp(s, s[i..))。区間を受ける lcp は木を切り出さないので、特化したアルゴリズムを使わない書き比べになる。
#include <string>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/string/PersistentString.hpp"

struct Solver {
  PersistentString s;
  vector<int> z;
  explicit Solver(const string &str) : s(str) {}
  void run() {
    const int n = s.size();
    z.assign(n, 0);
    if (n) z[0] = n;
    for (int i = 1; i < n; ++i) z[i] = s.lcp(0, s, i);
  }
  const vector<int> &answer() const { return z; }
};
