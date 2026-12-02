#pragma once
#include "pj.hpp"

// 配列をそのまま持って、区間 XOR は毎回 xor し直す。O(1) 更新 / O(N) 取得。
// 比較の下限を置くための実装なので、大きいケースでは TLE する。
struct Solver {
  vector<i64> a;
  explicit Solver(const vector<i64> &v) : a(v) {}
  void set(int p, i64 x) { a[p] = x; }
  i64 range_xor(int l, int r) {
    i64 res = 0;
    for (int i = l; i < r; ++i) res ^= a[i];
    return res;
  }
};
