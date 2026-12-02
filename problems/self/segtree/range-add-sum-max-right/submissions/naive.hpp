#pragma once
#include "pj.hpp"

// 愚直解 (提出ではない)。参照実装と小さい入力で突き合わせる。
struct Solver {
  vector<i64> a;
  explicit Solver(const vector<i64> &v) : a(v) {}
  void add(int l, int r, i64 x) {
    for (int i = l; i < r; ++i) a[i] += x;
  }
  int max_right(int l, i64 k) {
    const int n = (int)a.size();
    i64 s = 0;
    for (int r = l; r < n; ++r) {
      s += a[r];
      if (s > k) return r;
    }
    return n;
  }
};
