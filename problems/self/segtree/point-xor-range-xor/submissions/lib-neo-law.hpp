#pragma once
#include "pj.hpp"
#include "neo/base/ds/range/SegmentTree.hpp"

// 自前の XOR の群を SegmentTree に渡す。monoid::Sum のような名前の特殊化は無いので、inv と commute から
// 8 分の接頭辞積の木 (WideGroupTree) が選ばれる。
// 比べる相手は lib-neo-generic.hpp (汎用の二分木) と naive.hpp。
struct XorGroup {
  using T = i64;
  using commute = void;
  static constexpr T ti() { return 0; }
  static constexpr T op(T a, T b) { return a ^ b; }
  static constexpr T inv(T a) { return a; }
};

struct Solver {
  SegmentTree<XorGroup> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void set(int p, i64 x) { seg.set(p, x); }
  i64 range_xor(int l, int r) { return seg.prod(l, r); }
};
