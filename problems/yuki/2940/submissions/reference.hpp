#pragma once
#include <cstddef>

// yukicoder 2940 (Sigma Sigma Div Floor Problem) の自己完結の参照実装。
// Σ_{i≤N} Σ_{j≤i} ⌊i/j⌋ = Σ_{t≤N} (N − t + 1) d(t) = (N + 1) D(N) − Σ_{t≤N} t·d(t) と直す。
// D(N) = Σ_{t≤N} d(t) = Σ_{k≤N} ⌊N/k⌋ は双曲線の対称性で O(√N)。
// Σ_{t≤N} t·d(t) = Σ_{d≤N} d·T(⌊N/d⌋) (T(x) = x(x+1)/2) は ⌊N/d⌋ が同じ区間ごとにまとめて O(√N)。
// 答えは 998244353 で割った余り。1 ≤ N ≤ 10^15 で使う。
namespace yuki2940_internal {
using u64 = unsigned long long;
using u128 = unsigned __int128;
constexpr u64 MOD = 998244353;

inline u64 isqrt(u64 n) {
  u64 r = (u64)__builtin_sqrtl((long double)n);
  while ((u128)r * r > n) --r;
  while ((u128)(r + 1) * (r + 1) <= n) ++r;
  return r;
}

// D(n) = Σ_{t≤n} d(t)。双曲線 xy ≤ n の格子点を、対称性で半分にして数える。O(√n)。
inline u128 divisor_count_sum_slow(u64 n) {
  if (n == 0) return 0;
  const u64 s = isqrt(n);
  u128 l = 0;
  for (u64 i = 1; i <= s; ++i) l += n / i;
  return 2 * l - (u128)s * s;
}

// Σ_{t≤n} t·d(t) mod MOD。d は 1 から n までの約数の個数で、d(t) = Σ_{d|t} 1 なので
// Σ_{t≤n} t·d(t) = Σ_{d≤n} d·T(⌊n/d⌋)。⌊n/d⌋ が同じ区間 [l, r] をまとめる。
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
  const u64 dn = (u64)(divisor_count_sum_slow(n) % MOD);
  const u64 sum = sum_t_times_divisor_count(n);
  const u64 np1 = (n + 1) % MOD;
  return (u64)(((u128)np1 * dn % MOD + MOD - sum) % MOD);
}
