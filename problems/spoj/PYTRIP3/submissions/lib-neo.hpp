#pragma once
// 斜辺が n の組の数は (g(n) - 1) / 2。g は、p ≡ 1 (mod 4) の素因数の指数 e ごとに 2e + 1 を掛ける乗法的関数
// (r_2(n^2) = 4 g(n))。よって答えは (Σ_{n <= N} g(n) - N) / 2。
// g(p) は p ≡ 1 (mod 4) で 3、ほかは 1 なので、素数の上の和は π(x) と Σ_{p <= x} χ4(p) から 2 π(x) - [x >= 2] + Σ χ4(p)。
#include "neo/algo/count/nt/MultiplicativePrefixSums.hpp"

struct Solver {
  const u64 n;
  u64 ans = 0;
  Solver(u64 n) : n(n) {}

  void run() {
    const MultiplicativePrefixSums s(n);
    using P = PrimePowerSums<long long, 2>;
    const auto ps = s.prime_prefix_sums(
        [](u64 p) { return P({1, p % 2 == 0 ? 0 : p % 4 == 1 ? 1 : -1}); },
        [](u64 x) { return P({(long long)x, x % 4 == 1 || x % 4 == 2 ? 1 : 0}); });
    vector<u64> g;
    g.reserve(ps.size());
    for (const auto &e : ps) g.push_back(2 * e.v[0] - (e.v[0] > 0) + e.v[1]);
    const u64 total = s.prefix_sum(g, [](u64 p, unsigned e) -> u64 { return p % 4 == 1 ? 2 * e + 1 : 1; });
    ans = (total - n) / 2;
  }

  u64 answer() const { return ans; }
};
