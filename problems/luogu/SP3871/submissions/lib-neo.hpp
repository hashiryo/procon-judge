#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/multiplicative_table.hpp"

// NeoLibrary の totient_table で φ の表を作る提出。累積和を取り、
// Σ_{1 <= i, j <= N} gcd(i, j) = Σ_{d <= N} φ(d) ⌊N/d⌋^2 を、⌊N/d⌋ が変わらない区間ごとに
// まとめる。Σ_{i < j} = (この和 - N(N+1)/2) / 2。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using u64 = unsigned long long;
  u64 N = 1;
  for (auto n : ns) N = std::max(N, n);
  const std::vector<int> phi = totient_table<int>((int)N);
  std::vector<u64> sum(N + 1);
  for (u64 i = 1; i <= N; ++i) sum[i] = sum[i - 1] + (u64)phi[i];

  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) {
    u64 f = 0;
    for (u64 l = 1, r; l <= n; l = r + 1) {
      const u64 q = n / l;
      r = n / q;
      f += (sum[r] - sum[l - 1]) * q * q;
    }
    res.push_back((f - n * (n + 1) / 2) / 2);
  }
  return res;
}
