#pragma once
#include "common.hpp"

// 愚直解 (提出ではない)。[l, r) を左から掛ける。参照実装と小さい入力で突き合わせる。
struct Solver {
  vector<Aff> a;
  explicit Solver(const vector<Aff> &v) : a(v) {}
  Aff query(int l, int r) const {
    Aff x = a[l];
    for (int i = l + 1; i < r; ++i) x = aff_mul(x, a[i]);
    return x;
  }
};
