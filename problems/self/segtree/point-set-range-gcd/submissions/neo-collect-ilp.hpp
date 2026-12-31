#pragma once
#include "pj.hpp"
#include <numeric>
#include "_shared/segprod/_generic_collect_ilp.hpp"

// 直す案 (problems/_shared/segprod/_generic_collect_ilp.hpp) の汎用の二分木に、最大公約数のモノイドを渡す。
struct Solver {
  struct GcdM {
    using T = i64;
    static T ti() { return 0; }
    static T op(T a, T b) { return std::gcd(a, b); }
  };
  SegmentTree<GcdM> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void set(int p, i64 x) { seg.set(p, x); }
  i64 gcd(int l, int r) { return seg.prod(l, r); }
};
