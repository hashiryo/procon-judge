#pragma once

// pj testdata crosscheck の愚直解。1 <= i, j <= n のすべての組で i j gcd(i,j) を足す
// O(n^2 log n)。seed 1000 以上が出す n <= 1000 の入力だけで使う。
namespace p3768_brute {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u64 gcd_u64(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}
}  // namespace p3768_brute

inline unsigned long long run(unsigned long long mod, unsigned long long n) {
  using namespace p3768_brute;
  u64 ans = 0;
  for (u64 i = 1; i <= n; ++i)
    for (u64 j = 1; j <= n; ++j) {
      const u64 g = gcd_u64(i, j);
      ans = (u64)((ans + (u128)(i % mod) * (j % mod) % mod * (g % mod)) % mod);
    }
  return ans;
}
