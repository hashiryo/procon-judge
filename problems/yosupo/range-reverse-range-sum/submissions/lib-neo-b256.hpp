#pragma once
// 比較用。lib-neo と同じ Sequence で、塊の大きさを既定の 64 から 256 にする。大きいほど木の節が減って浅くなり、塊の端で値を移す量が増える。
#include <vector>

#include "pj.hpp"
#include "neo/base/ds/range/segtree/Sum.hpp"
#include "neo/base/ds/seq/Sequence.hpp"

struct Solver {
  Sequence<monoid::Sum<i64>, true, 256> seq;

  explicit Solver(const std::vector<i64> &a) : seq(a) {}

  void reverse(int l, int r) { seq.reverse(l, r); }

  i64 sum(int l, int r) { return seq.prod(l, r); }
};
