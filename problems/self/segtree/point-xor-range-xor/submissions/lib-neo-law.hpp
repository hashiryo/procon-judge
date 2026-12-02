#pragma once
#include "pj.hpp"
#include "_shared/lawtree/lawtree.hpp"

// 自前の XOR の群を法則で選ぶ口 (lawtree::LawSegmentTree) に渡す。monoid::Sum のような名前の特殊化は
// 無いので、inv と commute から 8 分の接頭辞積の木 (GroupWide) が選ばれる。
// 比べる相手は lib-neo-generic.hpp (汎用の二分木) と naive.hpp。
struct XorGroup {
  using T = i64;
  using commute = void;
  static constexpr T ti() { return 0; }
  static constexpr T op(T a, T b) { return a ^ b; }
  static constexpr T inv(T a) { return a; }
};

struct Solver {
  lawtree::LawSegmentTree<XorGroup> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void set(int p, i64 x) { seg.set(p, x); }
  i64 range_xor(int l, int r) { return seg.prod(l, r); }
};
