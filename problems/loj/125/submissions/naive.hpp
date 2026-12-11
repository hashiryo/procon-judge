#pragma once

// 比べ相手の提出。ライブラリは読まない。⌊n/d⌋ が同じ区間を素直なループで回し、
// Σ_{d<=n} (2d^2 + 3d + 5) ⌊n/d⌋ を出す。lib-neo との違いは区間の列挙だけ。
namespace loj125_naive {
using u64 = unsigned long long;
using u128 = unsigned __int128;
inline constexpr u64 MOD = 998244353ull;

inline u64 weight_sum(u64 x) {
  if (x == 0) return 0;
  const u128 x1 = x, x2 = (u128)x * (x + 1), x3 = (u128)x * (x + 1) * (2 * x1 + 1);
  return (u64)((2 * (x3 / 6) + 3 * (x2 / 2) + 5 * x1) % MOD);
}
}  // namespace loj125_naive

inline unsigned long long run(unsigned long long n) {
  using namespace loj125_naive;
  u64 ans = 0, prev = 0;  // prev = 前の区間の終わり
  for (u64 l = 1, r; l <= n; l = r + 1) {
    const u64 q = n / l;
    r = n / q;
    const u64 s = (weight_sum(r) + MOD - weight_sum(prev)) % MOD;
    ans = (u64)((ans + (u128)(q % MOD) * s) % MOD);
    prev = r;
  }
  return ans;
}
