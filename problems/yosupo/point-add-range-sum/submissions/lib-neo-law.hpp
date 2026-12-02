#pragma once
#include "pj.hpp"
#include "_shared/lawtree/lawtree.hpp"

// 自前の和の struct を法則で選ぶ口 (lawtree::LawSegmentTree) に渡す。名前が monoid::Sum でないので
// NeoLibrary の名前の特殊化は効かず、inv と commute から 8 分の接頭辞和の木 (GroupWide) が選ばれる。
// 比べる相手は lib-neo.hpp (monoid::Sum の特殊化) と segtree.hpp (汎用の二分木)。
struct SumGroup {
  using T = i64;
  using commute = void;
  static constexpr T ti() { return 0; }
  static constexpr T op(T a, T b) { return a + b; }
  static constexpr T inv(T a) { return -a; }
};

struct Solver {
  lawtree::LawSegmentTree<SumGroup> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void add(int p, i64 x) { seg.mul(p, x); }
  i64 sum(int l, int r) { return seg.prod(l, r); }
};
