#pragma once
#include "pj.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/ds/range/segtree/Composite.hpp"

// NeoLibrary の SegmentTree に monoid::Composite<ZMod<998244353>> を渡す (lib-neo.hpp と同じ木)。
// 問い合わせは prod_eval で、区間の関数を合成せずに x へ当てた結果を返す。
struct Solver {
  using Z = ZMod<998244353>;
  using CM = monoid::Composite<Z>;
  SegmentTree<CM> seg;
  explicit Solver(const vector<array<i64, 2>> &f) : seg(int(f.size()), [&](int i) { return CM::T{Z(f[i][0]), Z(f[i][1])}; }) {}
  void set(int p, i64 c, i64 d) { seg.set(p, {Z(c), Z(d)}); }
  i64 query(int l, int r, i64 x) { return seg.prod_eval(l, r, Z(x)).val(); }
};
