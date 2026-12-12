#pragma once

// pj testdata crosscheck の愚直解。範囲のすべての組 (x, y) を 2 重ループで見て、
// gcd(x, y) != 1、x/gcd != 1、y/gcd != 1 を満たす組を数える。
// 小さい種 (seed 1000 以上、R <= 190 ほど) だけで使う。
namespace atcoder_abc206_e_brute {
inline unsigned long long gcd_u64(unsigned long long a, unsigned long long b) {
  while (b) {
    const unsigned long long t = a % b;
    a = b, b = t;
  }
  return a;
}
}  // namespace atcoder_abc206_e_brute

inline unsigned long long run(int l, int r) {
  using namespace atcoder_abc206_e_brute;
  unsigned long long cnt = 0;
  for (int x = l; x <= r; ++x)
    for (int y = l; y <= r; ++y) {
      const unsigned long long g = gcd_u64((unsigned long long)x, (unsigned long long)y);
      if (g != 1 && (unsigned long long)x != g && (unsigned long long)y != g) ++cnt;
    }
  return cnt;
}
