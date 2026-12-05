#pragma once
#include "common.hpp"

// 参照実装 (提出でもある)。普通の非再帰のセグメント木。前計算 O(N)、クエリ O(log N)。
struct Solver {
  int sz = 1;
  vector<Aff> d;
  explicit Solver(const vector<Aff> &a) {
    const int n = (int)a.size();
    while (sz < n) sz <<= 1;
    d.assign(2 * sz, Aff{1, 0});
    for (int i = 0; i < n; ++i) d[sz + i] = a[i];
    for (int k = sz - 1; k >= 1; --k) d[k] = aff_mul(d[2 * k], d[2 * k + 1]);
  }
  Aff query(int l, int r) const {
    Aff x{1, 0}, y{1, 0};
    for (int a = l + sz, b = r + sz; a < b; a >>= 1, b >>= 1) {
      if (a & 1) x = aff_mul(x, d[a++]);
      if (b & 1) y = aff_mul(d[--b], y);
    }
    return aff_mul(x, y);
  }
};
