#pragma once
#include "pj.hpp"
#include "_shared/seqgap/seq_noinline.hpp"

// Sequence.hpp の試作 seq_noinline (problems/_shared/seqgap/seq_noinline.hpp) を AffineSum<ZMod<998244353>> の道で使う。
struct Solver {
  using Z= ZMod<998244353>;
  Sequence<monoid::AffineSum<Z>, true> t;
  explicit Solver(const vector<i64> &a) : t(vector<Z>(a.begin(), a.end())) {}
  void insert(int i, i64 x) { t.insert(i, Z(x)); }
  void erase(int i) { t.erase(i); }
  void reverse(int l, int r) { t.reverse(l, r); }
  void affine(int l, int r, i64 b, i64 c) { t.apply(l, r, {Z(b), Z(c)}); }
  i64 sum(int l, int r) { return t.prod(l, r).val(); }
};
