#pragma once

// 期待出力を作る参照実装。Σ_{i=1}^{n} σ(i) = Σ_{d=1}^{n} d ⌊n/d⌋ を、⌊n/d⌋ が変わらない区間ごとに
// Σ d をまとめて足す。Σ d は 5×10^23 ほどになるので 128 bit で出してから 10^9+7 で割る。
namespace cses1082_internal {
using u64 = unsigned long long;
using u128 = unsigned __int128;
constexpr u64 MOD = 1000000007;
}  // namespace cses1082_internal

inline unsigned long long run(unsigned long long n) {
  using namespace cses1082_internal;
  u64 ans = 0;
  for (u64 l = 1, r; l <= n; l = r + 1) {
    const u64 q = n / l;
    r = n / q;
    const u64 cnt = r - l + 1;
    const u128 sum = ((u128)l + r) * cnt / 2;  // Σ_{d=l}^{r} d
    ans = (ans + (u64)((u128)(q % MOD) * (sum % MOD) % MOD)) % MOD;
  }
  return ans;
}
