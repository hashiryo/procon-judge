#pragma once
#include "pj.hpp"
#include "neo/base/ds/range/segtree/assign.hpp"

// NeoLibrary の SegmentTree に monoid::AssignMin<long long> を渡す。中身は子を 16 個持つ遅延セグ木で、
// max_right は今の prod を使った二分探索 (O(log^2 n))。
struct Solver {
  SegmentTree<monoid::AssignMin<i64>> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void assign(int l, int r, i64 x) { seg.apply(l, r, x); }
  int first_less(int l, i64 x) { return seg.max_right(l, [x](i64 v) { return v >= x; }); }
};
