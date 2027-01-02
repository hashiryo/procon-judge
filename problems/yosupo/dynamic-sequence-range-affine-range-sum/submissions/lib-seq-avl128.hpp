#pragma once
#include "pj.hpp"
#include "_shared/seqavl/seq_avl.hpp"
// Sequence.hpp の試作 (FA の道を範囲を共有する AVL 木にしたもの) (塊の大きさを 128 にしたもの)。AffineSum<ZMod<998244353>> の道で使う。
struct Solver {
  using Z = ZMod<998244353>;
  Sequence<monoid::AffineSum<Z>, true, 128> t;
  explicit Solver(const vector<i64> &a) : t(vector<Z>(a.begin(), a.end())) {}
  void insert(int i, i64 x) { t.insert(i, Z(x)); }
  void erase(int i) { t.erase(i); }
  void reverse(int l, int r) { t.reverse(l, r); }
  void affine(int l, int r, i64 b, i64 c) { t.apply(l, r, {Z(b), Z(c)}); }
  i64 sum(int l, int r) { return t.prod(l, r).val(); }
};
