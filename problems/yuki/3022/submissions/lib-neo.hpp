#pragma once
#include <array>
#include <vector>

#include "neo/base/core/nt/inv_gcd.hpp"

// NeoLibrary の inv_gcd で N k ≡ -M (mod 10^9) を解く。法 10^9 は 2^9 5^9 の合成数なので、
// g = gcd(N mod 10^9, 10^9) が -M を割るときだけ解があり、最小の正整数解は
// (N/g)^{-1} (-M/g) mod (10^9/g) を [1, 10^9/g] に直したもの。
inline std::vector<long long> run(const std::vector<std::array<unsigned long long, 2>> &qs) {
  constexpr unsigned long long MOD = 1000000000ull;
  std::vector<long long> res;
  res.reserve(qs.size());
  for (const auto &q : qs) {
    const unsigned long long r = q[0] % MOD;
    const unsigned long long m = q[1] % MOD;
    const auto [g, x] = inv_gcd(r, MOD);
    const unsigned long long t = m == 0 ? 0 : MOD - m;  // (-M) mod 10^9
    if (t % g) {
      res.push_back(-1);
      continue;
    }
    const unsigned long long mq = MOD / g;
    unsigned long long k = mq == 1 ? 0 : (unsigned long long)((unsigned __int128)(t / g) * x % mq);
    if (k == 0) k = mq;
    res.push_back((long long)k);
  }
  return res;
}
