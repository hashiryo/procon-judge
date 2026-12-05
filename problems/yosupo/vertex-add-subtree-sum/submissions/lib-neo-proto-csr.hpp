#pragma once
#include "pj.hpp"
#include "neo/base/ds/range/segtree/Sum.hpp"
#include "_shared/tree-skeleton-proto/HeavyLightDecomposition.hpp"

// 試作 (段 0): 今の HeavyLightDecomposition の写しに、子の CSR を構築のときに常に組む段を足したもの。
// 問いの書き方は lib-neo.hpp と同じ (部分木の区間に SegmentTree<monoid::Sum<i64>> を載せる)。
struct Solver {
  HeavyLightDecomposition h;
  SegmentTree<monoid::Sum<i64>> seg;
  Solver(int n, const vector<i64> &a, const vector<int> &par) : h(par), seg(n, [&](int i) { return a[h.to_vertex(i)]; }) {}
  void add(int u, i64 x) { seg.mul(h.to_seq(u), x); }
  i64 subtree_sum(int u) {
    auto [l, r] = h.subtree(u);
    return seg.prod(l, r);
  }
};
