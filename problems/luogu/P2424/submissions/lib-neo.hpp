#pragma once
#include "neo/base/core/nt/quotient.hpp"
// NeoLibrary の enumerate_quotients で ⌊n/i⌋ が同じ区間をまとめ、
// Σσ(n) = Σ_{x<=n} x⌊n/x⌋ = Σ_{区間 (l, r], 商 q} q·(T(r) - T(l)) を O(√n) で出す。
// Y <= 2×10^9 < 2^53 なので、enumerate_quotients の前提を満たす。
namespace p2424_quot {
using u64 = unsigned long long;
using u128 = unsigned __int128;
[[gnu::always_inline]] inline u128 tri(u64 a) { return (u128)a * (a + 1) / 2; }
inline u128 sigma_sum(u64 n) {
  u128 s = 0;
  for (auto [q, l, r] : enumerate_quotients(n)) s += (u128)q * (tri(r) - tri(l));
  return s;
}
}
inline unsigned long long run(unsigned long long x, unsigned long long y) {
  return (unsigned long long)(p2424_quot::sigma_sum(y) - p2424_quot::sigma_sum(x - 1));
}
