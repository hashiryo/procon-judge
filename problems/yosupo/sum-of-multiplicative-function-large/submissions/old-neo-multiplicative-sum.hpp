#pragma once
// NeoLibrary の 2026-12-26 までの sum_on_primes.hpp の写し。比較用。
// 中身は _shared/old-neo/sum_on_primes.hpp。素数の累乗和も乗法的関数の和も、商が同じ組をまとめて回す篩で求める形。
#include "common.hpp"
#include "_shared/old-neo/sum_on_primes.hpp"
#include "neo/base/core/algebra/ZMod.hpp"

struct Solver {
  u64 n, a, b;
  u32 ans = 0;

  Solver(u64 n_, u64 a_, u64 b_) : n(n_), a(a_), b(b_) {}

  void run() {
    if (n == 0) {
      ans = 0;
      return;
    }
    using Zm = ZMod<MF_MOD>;
    const Zm am = Zm(a), bm = Zm(b);
    auto ps = old_neo::sums_of_powers_on_primes<Zm>(n, 1);  // ps[0] = sum 1, ps[1] = sum p
    // 素数の上では f(p) = a + b p。f(p^e) = a e + b p。
    auto f = [&](u64 p, int e) { return am * Zm(e) + bm * Zm(p); };
    ans = old_neo::multiplicative_sum<Zm>(am * ps[0] + bm * ps[1], f).val();
  }

  u64 answer() const { return ans; }
};
