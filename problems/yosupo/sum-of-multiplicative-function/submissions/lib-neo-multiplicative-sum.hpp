#pragma once
// NeoLibrary の sum_on_primes の sums_of_powers_on_primes と multiplicative_sum。大きい N の篩と乗法的関数の和は、中で
// MultiplicativePrefixSums を使う。剰余の型は ZMod。
#include "common.hpp"
#include "neo/algo/count/nt/sum_on_primes.hpp"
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
    auto ps = sums_of_powers_on_primes<Zm>(n, 1);  // ps[0] = sum 1, ps[1] = sum p
    // 素数の上では f(p) = a + b p。f(p^e) = a e + b p。
    auto f = [&](u64 p, int e) { return am * Zm(e) + bm * Zm(p); };
    ans = multiplicative_sum<Zm>(am * std::move(ps[0]) + bm * std::move(ps[1]), f).val();
  }

  u64 answer() const { return ans; }
};
