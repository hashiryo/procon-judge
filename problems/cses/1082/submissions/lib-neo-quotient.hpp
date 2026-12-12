#pragma once
#include "neo/base/core/nt/quotient.hpp"

// NeoLibrary の quotient.hpp の for_each_quotient(n) を使う提出。
// Σ_{i=1}^{n} σ(i) = Σ_{d=1}^{n} d ⌊n/d⌋ で、⌊n/d⌋ が変わらない区間ごとに Σ d をまとめて足す。
// Σ d は 5×10^23 ほどになるので 128 bit で出してから 10^9+7 で割る。
inline unsigned long long run(unsigned long long n) {
  using u64 = unsigned long long;
  using u128 = unsigned __int128;
  constexpr u64 MOD = 1000000007;
  u64 ans = 0;
  for_each_quotient(n, [&](u64 q, u64 l, u64 r) {
    const u128 cnt = r - l;
    const u128 sum = ((u128)l + 1 + r) * cnt / 2;  // Σ_{d=l+1}^{r} d
    ans = (ans + (u64)((u128)(q % MOD) * (sum % MOD) % MOD)) % MOD;
  });
  return ans;
}
