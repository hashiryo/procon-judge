#pragma once
#include "pj.hpp"
#include "neo/base/core/util/predicate.hpp"
#include "neo/base/ds/range/segtree/Min.hpp"

// NeoLibrary の SegmentTree に monoid::Min<long long> を渡し、max_right に形の決まった述語 Ge<long long>
// を渡す。中身は子を 16 個持つ最小の木で、段ごとに 16 個の子を AVX2 の 1 回の比較と movemask で見て、
// 最初に x 未満になる位置へ下りる。ラムダを受ける lib-neo と比べるためのもの。非 x86 はスカラーの道。
struct Solver {
  SegmentTree<monoid::Min<i64>> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void set(int p, i64 x) { seg.set(p, x); }
  int first_less(int l, i64 x) { return seg.max_right(l, Ge<i64>{x}); }
};
