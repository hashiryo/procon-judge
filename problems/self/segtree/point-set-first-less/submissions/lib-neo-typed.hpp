#pragma once
#include "pj.hpp"
#include "_shared/maxright/min.hpp"

// 最小の木の写し (problems/_shared/maxright/min.hpp) に、形の決まった述語 ge(x) を受ける max_right を
// 使う提出。段ごとに 16 個の子の最小と x を AVX2 で比べ、movemask と ctz で最初に x 未満になる子を選んで下りる。
// ラムダを受ける lib-neo と比べるためのもの。非 x86 はスカラーの道になる。
struct Solver {
  maxright::Min<i64> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void set(int p, i64 x) { seg.set(p, x); }
  int first_less(int l, i64 x) { return seg.max_right(l, maxright::ge<i64>{x}); }
};
