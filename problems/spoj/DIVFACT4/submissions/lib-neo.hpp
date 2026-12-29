#pragma once
// N! = Π p^{v_p} の約数の個数は Π (v_p + 1)。
// p <= √N の v_p は Legendre の式で数える。p > √N は v_p = ⌊N/p⌋ なので、同じ値 q を持つ素数の個数
// π(⌊N/q⌋) - π(max(⌊N/(q+1)⌋, ⌊√N⌋)) ぶん (q + 1) を掛ける。π の値は MultiplicativePrefixSums の素数の個数の表で引く。
#include <algorithm>
#include <cmath>
#include "neo/algo/count/nt/MultiplicativePrefixSums.hpp"
#include "neo/base/core/nt/enumerate_primes.hpp"
#include "neo/base/core/nt/mod64.hpp"

struct Solver {
  const vector<array<u64, 2>> &queries;
  vector<u64> ans;
  Solver(const vector<array<u64, 2>> &queries) : queries(queries) {}

  static u64 solve(u64 n, u64 mod) {
    if (n < 2) return 1 % mod;
    u64 root = sqrtl((long double)n);
    while (root * root > n) --root;
    while ((root + 1) * (root + 1) <= n) ++root;
    u64 res = 1 % mod;
    for (const u32 p : enumerate_primes(root)) {
      u64 v = 0;
      for (u64 x = n / p; x; x /= p) v += x;
      res = mul_mod(res, v + 1, mod);
    }
    const MultiplicativePrefixSums s(n);
    const auto pi = s.prime_counts();  // std::uint64_t は Linux で u64 と別の型なので auto で受ける
    auto count = [&](u64 x) { return pi[*s.index_of(x)]; };
    const u64 base = count(root);
    for (u64 q = 1; q <= n / (root + 1); ++q) {
      const u64 hi = count(n / q);
      const u64 lo = n / (q + 1) > root ? count(n / (q + 1)) : base;
      if (hi > lo) res = mul_mod(res, pow_mod(q + 1, hi - lo, mod), mod);
    }
    return res;
  }

  void run() {
    for (const auto &[n, mod] : queries) ans.push_back(solve(n, mod));
  }

  const vector<u64> &answer() const { return ans; }
};
