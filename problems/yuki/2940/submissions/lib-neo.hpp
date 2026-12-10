#pragma once
#include <cstddef>

#include "neo/algo/count/nt/divisor_count_sum.hpp"

// NeoLibrary の divisor_count_sum で yukicoder 2940 を解く提出。
// Σ_{i≤N} Σ_{j≤i} ⌊i/j⌋ = (N + 1) D(N) − Σ_{t≤N} t·d(t) と直す。D(N) は divisor_count_sum (凸包法、O(N^{1/3} log N))、
// Σ_{t≤N} t·d(t) = Σ_{d≤N} d·T(⌊N/d⌋) (T(x) = x(x+1)/2) は ⌊N/d⌋ が同じ区間ごとにまとめて O(√N)。
// 答えは 998244353 で割った余り。1 ≤ N ≤ 10^15 で使う。
namespace yuki2940_internal {
using u64 = unsigned long long;
using u128 = unsigned __int128;
constexpr u64 MOD = 998244353;

// Σ_{t≤n} t·d(t) mod MOD。⌊n/d⌋ が同じ区間 [l, r] をまとめる。
inline u64 sum_t_times_divisor_count(u64 n) {
  u64 ans = 0;
  for (u64 l = 1; l <= n;) {
    const u64 q = n / l, r = n / q;
    const u128 sum_d = (u128)(l + r) * (r - l + 1) / 2;  // Σ_{d=l..r} d
    const u64 tri = (u64)((u128)q * (q + 1) / 2 % MOD);
    ans = (ans + (u64)(sum_d % MOD) * tri) % MOD;
    l = r + 1;
  }
  return ans;
}
}  // namespace yuki2940_internal

inline unsigned long long run(unsigned long long n) {
  using namespace yuki2940_internal;
  if (n == 0) return 0;
  const u64 dn = (u64)(divisor_count_sum(n) % MOD);
  const u64 sum = sum_t_times_divisor_count(n);
  const u64 np1 = (n + 1) % MOD;
  return (u64)(((u128)np1 * dn % MOD + MOD - sum) % MOD);
}
