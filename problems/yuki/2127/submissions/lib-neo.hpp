#pragma once
#include "neo/base/core/nt/quotient.hpp"

// NeoLibrary の quotient.hpp の for_each_quotient(n) を使う提出。
// Σ_{i=1}^{n} (i mod j) = T(n) - j Σ_{i=1}^{n} ⌊i/j⌋ で、n = qj + r のとき
// Σ_{i=1}^{n} ⌊i/j⌋ = q (j(q-1)/2 + r + 1) なので、j Σ_i ⌊i/j⌋ = (q(q-1)/2) j² + q ((n+1) j - q j²)。
// q = ⌊n/j⌋ が変わらない j の区間ごとに j と j² の和をまとめて足す。総和は
// M T(n) - Σ_{j=1}^{min(n,m)} j Σ_i ⌊i/j⌋ で、j > n の項は 0 (⌊i/j⌋ = 0)。
namespace yuki2127_lib {
using u64 = unsigned long long;
using u128 = unsigned __int128;
constexpr u64 MOD = 998244353;
constexpr u64 INV2 = (MOD + 1) / 2;  // 2 * 499122177 = MOD + 1

inline u64 mul(u64 a, u64 b) { return (u64)((u128)a * b % MOD); }

// Σ_{i=a}^{b} i (1 <= a <= b)
inline u128 sum_i(u64 a, u64 b) { return ((u128)a + b) * (b - a + 1) / 2; }

// Σ_{i=a}^{b} i² (1 <= a <= b)
inline u128 sum_i2(u64 a, u64 b) {
  const u64 c = a - 1;
  return ((u128)b * (b + 1) * (2 * b + 1) - (u128)c * (c + 1) * (2 * c + 1)) / 6;
}
}  // namespace yuki2127_lib

inline unsigned long long run(unsigned long long n, unsigned long long m) {
  using namespace yuki2127_lib;
  const u64 L = n < m ? n : m;
  const u64 tri = mul(mul(n % MOD, (n + 1) % MOD), INV2);  // T(n)
  u64 ans = mul(m % MOD, tri);                            // M T(n)
  u64 s = 0;                                              // Σ_{j<=L} j Σ_i ⌊i/j⌋
  for_each_quotient(n, [&](u64 q, u64 l, u64 r) {
    const u64 hi = r < L ? r : L;  // 区間 (l, r] を j <= L で切る
    if (l >= hi) return;
    const u64 sj = (u64)(sum_i(l + 1, hi) % MOD);
    const u64 sj2 = (u64)(sum_i2(l + 1, hi) % MOD);
    const u64 half = mul(mul(q % MOD, (q - 1) % MOD), INV2);  // q(q-1)/2
    const u64 inner = (mul((n + 1) % MOD, sj) + MOD - mul(q % MOD, sj2)) % MOD;
    s = (s + mul(half, sj2) + mul(q % MOD, inner)) % MOD;
  });
  return (ans + MOD - s) % MOD;
}
