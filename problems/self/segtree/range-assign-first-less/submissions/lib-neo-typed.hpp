#pragma once
#include "pj.hpp"
#include "_shared/maxright/assignmin.hpp"

// 区間代入と区間最小の木の写し (problems/_shared/maxright/assignmin.hpp) に、形の決まった述語 ge(x) を
// 受ける max_right を使う提出。代入の残った部分木が一定になることを使い、段ごとに 16 個の子を AVX2 で
// x と比べて下りる。ラムダを受ける lib-neo-logn と比べるためのもの。非 x86 はスカラーの道になる。
struct Solver {
  maxright::AssignMin<i64> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void assign(int l, int r, i64 x) { seg.apply(l, r, x); }
  int first_less(int l, i64 x) { return seg.max_right(l, maxright::ge<i64>{x}); }
};
