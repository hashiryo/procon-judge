#pragma once

// pj testdata crosscheck の愚直解。i = 1..n の gcd(i, n) を足す。
// seed 1000 以上が出す n <= 10^5 の小さい入力だけで使う。
namespace luogu_p2303_brute {
using u64 = unsigned long long;

inline u64 gcd_ull(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}
}  // namespace luogu_p2303_brute

inline unsigned long long run(unsigned long long n) {
  using namespace luogu_p2303_brute;
  u64 ans = 0;
  for (u64 i = 1; i <= n; ++i) ans += gcd_ull(i, n);
  return ans;
}
