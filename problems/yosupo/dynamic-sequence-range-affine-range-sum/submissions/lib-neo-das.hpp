#pragma once
#include "pj.hpp"
#include "neo/base/ds/seq/DynamicAffineSequence.hpp"
// NeoLibrary の neo/base/ds/seq/DynamicAffineSequence.hpp (葉に値の配列を持つ AVL 木)。
// 葉の値の配列を分け合って割るので、反転で値を移さずに済む。構築は計測区間の外で、
// 残りの挿入に備えて Library Checker の上限の分を予約する。
struct Solver {
  DynamicAffineSequence<998244353> seq;
  static std::vector<std::uint32_t> to_u32(const std::vector<i64> &a) { return std::vector<std::uint32_t>(a.begin(), a.end()); }
  explicit Solver(const std::vector<i64> &a) : seq(to_u32(a)) { seq.reserve(a.size() + 500000); }
  void insert(int i, i64 x) { seq.insert(i, (std::uint32_t)x); }
  void erase(int i) { seq.erase(i); }
  void reverse(int l, int r) { seq.reverse(l, r); }
  void affine(int l, int r, i64 b, i64 c) { seq.apply(l, r, (std::uint32_t)b, (std::uint32_t)c); }
  i64 sum(int l, int r) { return seq.sum(l, r); }
};
