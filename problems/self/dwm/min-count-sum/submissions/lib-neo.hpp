#pragma once
// NeoLibrary の重み付き動的 wavelet matrix。値は 1 以上 10^9 以下なので、符号付き 31 bit に収まる。
#include "neo/base/ds/range/DynamicWaveletMatrixSum.hpp"

struct Solver {
  DynamicWaveletMatrixSum<long long, 31> wm;

  static DynamicWaveletMatrixSum<long long, 31> build(const vector<int> &a) {
    vector<long long> b(a.begin(), a.end());
    return DynamicWaveletMatrixSum<long long, 31>(std::move(b));
  }

  explicit Solver(const vector<int> &a) : wm(build(a)) {}

  void set(int c, int x) { wm.set(c, x); }
  int query(int l, int r, long long k) const { return wm.min_count_ge(l, r, k); }
};
