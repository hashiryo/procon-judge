#pragma once
#include "common.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/algo/count/nt/sum_on_primes.hpp"

// 素数の上での冪和 (Lucy DP) から、素数冪での値を与えて乗法的関数の総和を組む。
// 今の Library の lib-multiplicative-sum.hpp と同じ算法で、sums_of_powers_on_primes と
// multiplicative_sum を neo/algo/count/nt/sum_on_primes.hpp の版に、剰余を ZMod に替えたもの。
// 立方根までの r は 10^10 ほどで、Neo の版の前提 (N < 2^50) に収まる。
struct Solver {
  u128 n;
  i64 ans = 0;

  explicit Solver(u128 n) : n(n) {}

  void run() {
    using Z = ZMod<998244353>;
    Split s = split(n);
    const uint64_t r = s.r;
    Z sum = Z(s.tail.val());
    auto ps = sums_of_powers_on_primes<Z>(r, 2);
    auto f = [&](Z p, int e) { return p.pow(e - 1) * (p * (e + 1) - e); };
    auto g = [&](Z p, int e) { return p.pow(e + e - 1) * (p * (e + 1) - e); };
    sum += multiplicative_sum<Z>(2 * ps[1] - ps[0], f) * 3;
    sum += multiplicative_sum<Z>(2 * ps[2] - ps[1], g) * 3;
    sum += Z(r) * (r + 1) / 2;
    ans = sum.val();
  }

  i64 answer() const { return ans; }
};
