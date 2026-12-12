#pragma once
// 愚直解 (pj testdata crosscheck 用)。列と履歴をそのまま持ち、操作のたびに範囲を書き換えて
// 履歴を max で重ねる。小さい入力だけを想定する。
#include "pj.hpp"

struct Solver {
  int n;
  vector<long long> a;
  Solver(int n_, const vector<long long> &a_) : n(n_), a(a_) {}

  vector<long long> run(const vector<array<long long, 4>> &ops) {
    vector<long long> h = a, ans;
    for (auto &e : ops) {
      const int l = (int)e[1], r = (int)e[2];
      if (e[0] == 1) {
        for (int i = l; i < r; ++i) a[i] += e[3], h[i] = max(h[i], a[i]);
      } else if (e[0] == 2) {
        for (int i = l; i < r; ++i) a[i] = min(a[i], e[3]), h[i] = max(h[i], a[i]);
      } else if (e[0] == 3) {
        long long s = 0;
        for (int i = l; i < r; ++i) s += a[i];
        ans.push_back(s);
      } else if (e[0] == 4) {
        long long m = a[l];
        for (int i = l; i < r; ++i) m = max(m, a[i]);
        ans.push_back(m);
      } else {
        long long m = h[l];
        for (int i = l; i < r; ++i) m = max(m, h[i]);
        ans.push_back(m);
      }
    }
    return ans;
  }
};
