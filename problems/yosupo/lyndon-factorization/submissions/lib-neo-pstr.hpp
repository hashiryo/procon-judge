#pragma once
// NeoLibrary の neo/base/ds/string/PersistentString.hpp (永続文字列) だけを使い、Lyndon 分解を求める提出。
// 位置 i の右で次に小さい接尾辞の位置を単調スタックで求め、0 からその鎖をたどると分解になる。
// 接尾辞の大小は範囲を受ける compare で決め、特化したアルゴリズム (Duval) を使わない書き比べになる。
#include <string>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/string/PersistentString.hpp"

struct Solver {
  PersistentString s;
  vector<int> cut;
  explicit Solver(const string &str) : s(str) {}
  void run() {
    const int n = s.size();
    vector<int> nsv(n, n), st;
    st.reserve(n);
    for (int i = 0; i < n; ++i) {
      while (!st.empty() && s.compare(i, n - i, s, st.back(), n - st.back()) < 0) {
        nsv[st.back()] = i;
        st.pop_back();
      }
      st.push_back(i);
    }
    cut.clear();
    for (int i = 0; i < n; i = nsv[i]) cut.push_back(i);
    cut.push_back(n);
  }
  const vector<int> &answer() const { return cut; }
};
