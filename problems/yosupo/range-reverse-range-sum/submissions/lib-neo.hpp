#pragma once
// 反転の遅延を持つ列の木 (Sequence)。位置で切り貼りし、区間 [l, r) を切り出して反転・和を取る。
// 和は素の 64 bit (最悪 N * A_MAX = 2 * 10^14)。
#include <vector>

#include "pj.hpp"
#include "neo/base/ds/range/segtree/Sum.hpp"
#include "neo/base/ds/seq/Sequence.hpp"

struct Solver {
  Sequence<monoid::Sum<i64>, true> seq;

  explicit Solver(const std::vector<i64> &a) : seq(a) {}

  void reverse(int l, int r) { seq.reverse(l, r); }

  i64 sum(int l, int r) { return seq.prod(l, r); }
};
