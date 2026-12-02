#pragma once
#include "pj.hpp"
#include <limits>
#include "neo/base/ds/range/SegmentTree.hpp"

// NeoLibrary の SegmentTree に自前の構造体を渡す。標準の構造体ではないので、中身は二分木の汎用の遅延セグ木。
// 標準の構造体 monoid::AssignMin を渡す lib-neo と比べるための提出。
struct Solver {
  struct M {
    using T = i64;
    using E = i64;
    static T ti() { return numeric_limits<i64>::max(); }
    static T op(T a, T b) { return a < b ? a : b; }
    static void mp(T &v, E x) { v = x; }
    static void cp(E &pre, E suf) { pre = suf; }
  };
  SegmentTree<M> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void assign(int l, int r, i64 x) { seg.apply(l, r, x); }
  int first_less(int l, i64 x) { return seg.max_right(l, [x](i64 v) { return v >= x; }); }
};
