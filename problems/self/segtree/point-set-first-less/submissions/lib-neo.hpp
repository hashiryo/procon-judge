#pragma once
#include "pj.hpp"
#include "neo/base/ds/range/segtree/Min.hpp"

// NeoLibrary の SegmentTree に monoid::Min<long long> を渡す。中身は子を 16 個持つ最小の木。
// max_right は今の特殊化のラムダを受ける形 (子を 1 つずつ check しながらスカラーで下りる)。
struct Solver {
  SegmentTree<monoid::Min<i64>> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void set(int p, i64 x) { seg.set(p, x); }
  int first_less(int l, i64 x) { return seg.max_right(l, [x](i64 v) { return v >= x; }); }
};
