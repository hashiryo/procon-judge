#pragma once
#include "pj.hpp"
#include "neo/base/ds/range/segtree/AddSum.hpp"

// NeoLibrary の SegmentTree に monoid::AddSum<long long> を渡す。中身は差分を 2 本の 8 分木の接頭辞和に
// 持つ形で、max_right は今の prod を使った二分探索 (O(log^2 n))。
struct Solver {
  SegmentTree<monoid::AddSum<i64>> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void add(int l, int r, i64 x) { seg.apply(l, r, x); }
  int max_right(int l, i64 k) { return seg.max_right(l, [k](i64 v) { return v <= k; }); }
};
