#pragma once
#include "pj.hpp"
#include <limits>
#include "_shared/segprod/_generic_collect_ilp.hpp"

// 直す案 (problems/_shared/segprod/_generic_collect_ilp.hpp) の汎用の二分木に、自前の最小のモノイドを渡す。
struct Solver {
  struct RminQ {
    using T = i64;
    static T ti() { return numeric_limits<i64>::max(); }
    static T op(T a, T b) { return a < b ? a : b; }
  };
  SegmentTree<RminQ> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void set(int p, i64 x) { seg.set(p, x); }
  i64 minimum(int l, int r) { return seg.prod(l, r); }
};
