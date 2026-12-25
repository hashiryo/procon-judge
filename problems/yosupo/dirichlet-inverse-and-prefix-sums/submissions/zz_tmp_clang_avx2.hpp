#pragma once
// dirichlet_inverse_and_prefix_sums の Library Checker の最速 (2026-12-25 の時点)。
//
// https://judge.yosupo.jp/submission/426855 (reinsirk、cpp、ケースの最大 351 ms、2026-12-24) の写し。CC0-1.0。
// 方式: a < b ≤ √(N/a) の組ごとに t = ⌊N/(ab)⌋ を 3 か所で共有する O(N^{2/3}) (sirkit-cpp-library の
// DirichletPrefixSums)。gcc の x86-64 でだけ AVX2 を使う。
// 変えた所: ライブラリ部分を _shared/mulfunc/sirkit_dirichlet.hpp に置き、入出力をやめて base.cpp の Solver の口にした。
// 実験: 写しの AVX2 の道を clang でも使う (結果を見たら消す)。
#include "_shared/mulfunc/zz_tmp_sirkit_dirichlet_clang.hpp"

struct Solver {
  u64 n;
  vector<u32> F, H;
  Solver(u64 n_, vector<u32> f) : n(n_), F(std::move(f)) {}
  void run() {
    const sirkit::DirichletPrefixSumsMod<> layout(n);
    H = layout.inverse(F);
  }
  const vector<u32> &answer() const { return H; }
};
