#pragma once
#include <vector>

// pj testdata crosscheck の愚直解。x, y <= n のすべての組の gcd を取り、素数かを確かめる O(n^2)。
// seed 1000 以上が出す n <= 500 の入力だけで使う。
namespace luogu_p2568_brute {
using u64 = unsigned long long;

inline bool is_prime(u64 n) {
  if (n < 2) return false;
  for (u64 d = 2; d * d <= n; ++d)
    if (n % d == 0) return false;
  return true;
}

inline u64 gcd_ull(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}
}  // namespace luogu_p2568_brute

inline unsigned long long run(unsigned long long n) {
  using namespace luogu_p2568_brute;
  u64 ans = 0;
  for (u64 x = 1; x <= n; ++x)
    for (u64 y = 1; y <= n; ++y)
      if (is_prime(gcd_ull(x, y))) ++ans;
  return ans;
}
