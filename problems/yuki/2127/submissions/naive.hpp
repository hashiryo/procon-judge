#pragma once

// 比べ相手の素直な実装。n = qj + r のとき Σ_{i=1}^{n} (i mod j) = q j(j-1)/2 + r(r+1)/2 なので、
// j = 1..min(n, m) で 1 つずつ足し、j > n の分は T(n) をまとめて足す。998244353 で割った余りを返す。
// 1 ケース O(min(n, m)) で、m が 10^9 ほどの入力では時間切れになる。
namespace yuki2127_naive_internal {
using u64 = unsigned long long;
using u128 = unsigned __int128;
constexpr u64 MOD = 998244353;
inline u64 mod_u128(u128 x) { return (u64)(x % MOD); }
}  // namespace yuki2127_naive_internal

inline unsigned long long run(unsigned long long n, unsigned long long m) {
  using namespace yuki2127_naive_internal;
  const u64 L = n < m ? n : m;
  u64 ans = 0;
  for (u64 j = 1; j <= L; ++j) {
    const u64 q = n / j, r = n % j;
    ans = (ans + mod_u128((u128)q * j * (j - 1) / 2 + (u128)r * (r + 1) / 2)) % MOD;
  }
  if (m > n) ans = (ans + mod_u128((u128)(m - n) * ((u128)n * (n + 1) / 2))) % MOD;
  return ans;
}
