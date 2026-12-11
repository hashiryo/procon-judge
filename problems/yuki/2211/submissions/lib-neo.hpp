#pragma once
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/divisor_transform.hpp"

// NeoLibrary の multiple_zeta と multiple_mobius で解く提出。
// cnt[d] = #{i | d は A_i を割る} を倍数のゼータで作り、g[k] = 2^{cnt[k]} - 1 (mod 998244353) を
// メビウスで反転すると、gcd がちょうど k になる部分列 (取り出す位置の選び方) の個数になる。
inline std::vector<unsigned long long> run(const std::vector<unsigned int> &a, unsigned long long m) {
  using u64 = unsigned long long;
  constexpr u64 MOD = 998244353;
  const int M = (int)m;

  std::vector<int> cnt((std::size_t)M + 1, 0);
  for (auto x : a) ++cnt[x];
  multiple_zeta(cnt);

  std::vector<u64> pow2(a.size() + 1);
  pow2[0] = 1;
  for (std::size_t i = 1; i < pow2.size(); ++i) pow2[i] = pow2[i - 1] * 2 % MOD;

  std::vector<long long> g((std::size_t)M + 1, 0);
  for (int k = 1; k <= M; ++k) g[k] = (long long)((pow2[cnt[k]] + MOD - 1) % MOD);
  multiple_mobius(g);

  std::vector<u64> res((std::size_t)M);
  for (int k = 1; k <= M; ++k) {
    long long v = g[k] % (long long)MOD;
    if (v < 0) v += (long long)MOD;
    res[(std::size_t)k - 1] = (u64)v;
  }
  return res;
}
