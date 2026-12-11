#pragma once
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/multiplicative_table.hpp"

// NeoLibrary の totient_table で φ の表を作る提出。φ の累積和を取り、φ(p) = p - 1 に
// なる p を素数として、Σ_p (2 Φ(⌊n/p⌋) - 1) を足す。
inline unsigned long long run(unsigned long long n) {
  using u64 = unsigned long long;
  const int N = (int)n;
  const std::vector<int> phi = totient_table<int>(N);
  std::vector<u64> sum(N + 1);
  for (int i = 1; i <= N; ++i) sum[i] = sum[i - 1] + (u64)phi[i];
  u64 ans = 0;
  for (int p = 2; p <= N; ++p)
    if (phi[p] == p - 1) ans += 2 * sum[N / p] - 1;
  return ans;
}
