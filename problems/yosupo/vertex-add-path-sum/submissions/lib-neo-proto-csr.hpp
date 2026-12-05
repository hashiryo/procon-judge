#pragma once
#include "pj.hpp"
#include "neo/base/ds/range/segtree/Sum.hpp"
#include "_shared/tree-skeleton-proto/HeavyLightDecomposition.hpp"

// 試作 (段 0): 今の HeavyLightDecomposition の写しに、子の CSR を構築のときに常に組む段を足したもの。
// 問いの書き方は lib-neo.hpp と同じ (道を区間に分けて SegmentTree<monoid::Sum<i64>> の和を足す)。
struct Solver {
  HeavyLightDecomposition h;
  SegmentTree<monoid::Sum<i64>> seg;
  Solver(int n, const vector<i64> &a, const vector<array<int, 2>> &edges)
      : h(n, edges), seg(n, [&](int i) { return a[h.to_vertex(i)]; }) {}
  void add(int p, i64 x) { seg.mul(h.to_seq(p), x); }
  i64 path_sum(int u, int v) {
    i64 s = 0;
    h.path(u, v, [&](int l, int r) { s += seg.prod(min(l, r), max(l, r) + 1); });
    return s;
  }
};
