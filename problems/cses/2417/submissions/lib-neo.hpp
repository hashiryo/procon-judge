#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/divisor_transform.hpp"
#include "neo/base/core/nt/multiplicative_table.hpp"

// NeoLibrary の mobius_table と multiple_zeta で解く提出。
// cnt[d] = #{i | d が a_i を割る} を倍数のゼータで作り、互いに素な組の数 Σ_d μ(d) C(cnt[d], 2) を足す。
inline unsigned long long run(const std::vector<unsigned int> &a) {
  unsigned M = 1;
  for (auto x : a) M = std::max(M, x);

  std::vector<int> cnt((std::size_t)M + 1, 0);
  for (auto x : a) ++cnt[x];
  multiple_zeta(cnt);

  const std::vector<int> mu = mobius_table<int>((int)M);
  long long ans = 0;
  for (unsigned d = 1; d <= M; ++d) ans += (long long)mu[d] * cnt[d] * (cnt[d] - 1) / 2;
  return (unsigned long long)ans;
}
