#pragma once
#include "pj.hpp"
#include "neo/base/core/algebra/monoid/Sum.hpp"
#include "neo/base/ds/range/Fenwick.hpp"
#include "neo/base/ds/tree/HeavyLightDecomposition.hpp"

// NeoLibrary の HeavyLightDecomposition で部分木を位置の区間に写し、Fenwick<monoid::Sum<i64>> で和を引く。
// 区間の和は接頭辞和の差 [0, r) - [0, l) で求める。木は位置ごとの値の列から O(N) で組む。
struct Solver {
  HeavyLightDecomposition h;
  Fenwick<monoid::Sum<i64>> bit;
  Solver(int n, const vector<i64> &a, const vector<int> &par) : h(par) {
    vector<i64> seq(n);
    for (int i = 0; i < n; ++i) seq[h.to_seq(i)] = a[i];
    bit = Fenwick<monoid::Sum<i64>>(seq);
  }
  void add(int u, i64 x) { bit.add(h.to_seq(u), x); }
  i64 subtree_sum(int u) {
    auto [l, r] = h.subtree(u);
    return bit.prod(r) - bit.prod(l);
  }
};
