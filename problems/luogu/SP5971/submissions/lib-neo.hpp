#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/divisor_transform.hpp"
#include "neo/base/core/nt/multiplicative_table.hpp"

// NeoLibrary の totient_table で φ の表を作り、a[d] = d φ(d) を divisor_zeta で
// G(n) = Σ_{d | n} d φ(d) に置き換える提出。Σ_{i=1}^{n} lcm(i, n) = n (G(n) + 1) / 2。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using u64 = unsigned long long;
  u64 N = 1;
  for (auto n : ns) N = std::max(N, n);
  const std::vector<int> phi = totient_table<int>((int)N);
  std::vector<u64> g(N + 1, 0);
  for (u64 d = 1; d <= N; ++d) g[d] = d * (u64)phi[d];
  divisor_zeta(g);

  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) res.push_back(n * (g[n] + 1) / 2);
  return res;
}
