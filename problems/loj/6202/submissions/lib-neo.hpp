#pragma once
#include <cmath>
#include <vector>

#include "neo/algo/count/nt/sum_on_primes.hpp"

// NeoLibrary の sum_on_primes (power_sum_on_primes、Lucy_Hedgehog の DP) で
// Σ_{p <= n} p を出し、[l, r] の和を S(r) - S(l-1) で作る。
// l-1 が ⌊r/i⌋ の形 (CumSumQuotient が持つ位置) なら、r の DP の表から直接引く。
// そうでなければ l-1 用にもう 1 本 DP を回す。
namespace loj6202_neo {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u64 isqrt(u64 n) {
  u64 r = (u64)std::sqrt((double)n);
  while ((u128)(r + 1) * (r + 1) <= n) ++r;
  while ((u128)r * r > n) --r;
  return r;
}

// v が ⌊N/i⌋ の形か。CumSumQuotient(N) の表は、K = ⌊√N⌋ 以下の値と ⌊N/i⌋ の位置を持つ。
inline bool in_quotients(u64 N, u64 v) { return v <= isqrt(N) || N / (N / v) == v; }

// Σ_{p <= n} p。1 乗の和だけを作る (0 乗の和の表は作られない)。
inline u128 prime_sum(u64 n) {
  if (n < 2) return 0;
  return power_sum_on_primes<u128>(n, 1).sum();
}
}  // namespace loj6202_neo

inline unsigned __int128 run(unsigned long long l, unsigned long long r) {
  using namespace loj6202_neo;
  if (l <= 1) return prime_sum(r);
  const u64 lm = l - 1;
  if (in_quotients(r, lm)) {
    const auto p = power_sum_on_primes<u128>(r, 1);
    return p.sum() - p(lm);
  }
  return prime_sum(r) - prime_sum(lm);
}
