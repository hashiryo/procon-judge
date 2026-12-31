#pragma once
#include "pj.hpp"
#include "_shared/segprod/_generic_collect_ilp.hpp"

// 直す案 (problems/_shared/segprod/_generic_collect_ilp.hpp) の汎用の二分木に、自前の和と加算を渡す (汎用の遅延セグ木)。
struct Solver {
  struct RaddSum {
    using T = i64;
    using E = i64;
    static T ti() { return 0; }
    static T op(T a, T b) { return a + b; }
    static void mp(T &v, E x, int len) { v += x * len; }
    static void cp(E &pre, E suf) { pre += suf; }
  };
  SegmentTree<RaddSum> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void add(int l, int r, i64 x) { seg.apply(l, r, x); }
  i64 sum(int l, int r) { return seg.prod(l, r); }
};
