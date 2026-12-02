#pragma once
#include "pj.hpp"

// 愚直解 (提出ではない)。参照実装と小さい入力で突き合わせる。
struct Solver {
  vector<i64> a;
  explicit Solver(const vector<i64> &v) : a(v) {}
  void assign(int l, int r, i64 x) {
    for (int i = l; i < r; ++i) a[i] = x;
  }
  int first_less(int l, i64 x) {
    const int n = (int)a.size();
    for (int i = l; i < n; ++i)
      if (a[i] < x) return i;
    return n;
  }
};
