#pragma once
// 試作 (self-range-product-affine) の汎用の二分木 (_shared/segheavy/_generic_jump.hpp) を使う。木の形以外は元の提出と同じ。
// NeoLibrary の SegmentTree (neo/base/ds/range/SegmentTree.hpp)。前計算 O(N)、1 回の問いは O(log N)。
// 参照実装の手書きの木と同じ形で、前計算が軽い側の目安になる。
#include "common.hpp"
#include "_shared/segheavy/_generic_jump.hpp"
struct Solver {
  SegmentTree<AffMonoid> st;
  explicit Solver(const vector<Aff> &a) : st(a) {}
  Aff query(int l, int r) { return st.prod(l, r); }
};
