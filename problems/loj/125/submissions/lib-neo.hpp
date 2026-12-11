#pragma once
#include <vector>

#include "neo/base/core/nt/quotient.hpp"

// NeoLibrary の enumerate_quotients (⌊n/i⌋ が同じ i の区間) で、
// Σ_{i<=n} (2σ_2(i) + 3σ_1(i) + 5σ_0(i)) = Σ_{d<=n} (2d^2 + 3d + 5) ⌊n/d⌋
// を区間ごとにまとめる。Σ d^k は閉じた式で、割り切ってから 998244353 で割る。
namespace loj125_neo {
using u64 = unsigned long long;
using u128 = unsigned __int128;
inline constexpr u64 MOD = 998244353ull;

// Σ_{d<=x} (2d^2 + 3d + 5) mod MOD。
inline u64 weight_sum(u64 x) {
  if (x == 0) return 0;
  const u128 x1 = x, x2 = (u128)x * (x + 1), x3 = (u128)x * (x + 1) * (2 * x1 + 1);
  const u128 s = 2 * (x3 / 6) + 3 * (x2 / 2) + 5 * x1;
  return (u64)(s % MOD);
}
}  // namespace loj125_neo

inline unsigned long long run(unsigned long long n) {
  using namespace loj125_neo;
  u64 ans = 0;
  for (const auto &[q, l, r] : enumerate_quotients(n)) {
    const u64 s = (weight_sum(r) + MOD - weight_sum(l)) % MOD;  // (l, r] の和
    ans = (u64)((ans + (u128)(q % MOD) * s) % MOD);
  }
  return ans;
}
