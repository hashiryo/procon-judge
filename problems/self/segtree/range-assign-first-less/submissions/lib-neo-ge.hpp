#pragma once
#include "pj.hpp"
#include "neo/base/core/util/predicate.hpp"
#include "neo/base/ds/range/segtree/assign.hpp"

// NeoLibrary の SegmentTree に monoid::AssignMin<long long> を渡し、max_right に Ge<long long> を渡す。
// 代入の残った節は部分木が一定なので、根から l を含む節を下りながら、段ごとに 16 個の子を AVX2 の
// 1 回の比較と movemask で見て、最初に x 未満になる位置へ下りる。ラムダを受ける lib-neo と比べるための
// もの。非 x86 はスカラーの道。
struct Solver {
  SegmentTree<monoid::AssignMin<i64>> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void assign(int l, int r, i64 x) { seg.apply(l, r, x); }
  int first_less(int l, i64 x) { return seg.max_right(l, Ge<i64>{x}); }
};
