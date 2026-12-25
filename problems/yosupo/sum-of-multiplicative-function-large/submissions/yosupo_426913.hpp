#pragma once
// sum_of_multiplicative_function_large の Library Checker の最速 (2026-12-25 の時点)。
//
// https://judge.yosupo.jp/submission/426913 (reinsirk、cpp、ケースの最大 1355 ms、2026-12-24) の写し。CC0-1.0。
// 方式: Lucy の篩で素数の個数と和を商の列の上に作り、小さい素因数を切り離した min_25 の篩で乗法的関数の和に戻す
// (sirkit-cpp-library の MultiplicativePrefixSums)。O(n^{3/4} / log n)。
// 変えた所: ライブラリ部分と剰余の型を _shared/mulfunc/sirkit_multiplicative.hpp に置き、入出力をやめて
// base.cpp の Solver の口にした (main の 1 ケース分は sirkit_mf_solve)。
#include "_shared/mulfunc/sirkit_multiplicative.hpp"

struct Solver {
  u64 n, a, b;
  u32 ans = 0;
  Solver(u64 n_, u64 a_, u64 b_) : n(n_), a(a_), b(b_) {}
  void run() { ans = sirkit_mf_solve(n, u32(a), u32(b)); }
  u64 answer() const { return ans; }
};
