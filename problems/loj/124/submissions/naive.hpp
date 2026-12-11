#pragma once
#include <cstddef>
#include <vector>

// 比べ相手の提出。ライブラリは読まない。
// Σ_{i<=n} σ_k(i) = Σ_{d<=n} d^k ⌊n/d⌋ を使い、d^k の表を線形篩で作ってから足す。
// lib-neo は σ_k の表を線形篩で作って足すので、別の式から同じ値を出すことになる。
namespace loj124_naive {
using u64 = unsigned long long;
using u32 = unsigned int;
inline constexpr u64 MOD = 1000000007ull;

inline u64 pow_mod(u64 a, u64 e) {
  u64 r = 1, b = a % MOD;
  for (; e; e >>= 1, b = b * b % MOD)
    if (e & 1) r = r * b % MOD;
  return r;
}
}  // namespace loj124_naive

inline unsigned long long run(unsigned long long n, unsigned long long k) {
  using namespace loj124_naive;
  const u32 N = (u32)n;
  if (N == 0) return 0;
  // pw[d] = d^k。d^k は完全乗法的なので、線形篩で pw[i*p] = pw[i] * pw[p] と配れる。
  std::vector<u32> pw(std::size_t(N) + 1);
  std::vector<u32> primes;
  pw[1] = 1;
  for (u32 i = 2; i <= N; ++i) {
    if (!pw[i]) {
      primes.push_back(i);
      pw[i] = (u32)pow_mod(i, k);
    }
    for (u32 p : primes) {
      if ((u64)i * p > N) break;
      pw[std::size_t(i) * p] = (u32)((u64)pw[i] * pw[p] % MOD);
      if (i % p == 0) break;
    }
  }
  u64 ans = 0;
  for (u32 d = 1; d <= N; ++d) {
    ans += (u64)pw[d] * (n / d) % MOD;
    if (ans >= MOD) ans -= MOD;
  }
  return ans;
}
