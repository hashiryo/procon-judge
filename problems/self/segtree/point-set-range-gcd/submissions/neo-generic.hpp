#pragma once
#include "pj.hpp"
#include <numeric>
#include "neo/base/ds/range/SegmentTree.hpp"

// NeoLibrary の SegmentTree に自前の最大公約数のモノイドを渡す。標準の構造体ではないので、中身は二分木の汎用の形。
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
