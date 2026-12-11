#pragma once
#include <cmath>
// 期待出力を作る参照実装。Σ_{i=X}^{Y} σ(i) = Σσ(Y) - Σσ(X-1) で、Σσ(n) は
// 双曲線 xy <= n の対称性で O(√n) に出す。x1 = ⌊√n⌋、ymax = ⌊n/(x1+1)⌋ として、
//   Σσ(n) = Σ_{x<=x1} x⌊n/x⌋ + Σ_{y<=ymax} (T(⌊n/y⌋) - T(x1))
// を使う (T は三角数)。Y <= 2×10^9 で、答えは 64 bit。
namespace p2424_ref {
using u64 = unsigned long long;
using u128 = unsigned __int128;
[[gnu::always_inline]] inline u64 isqrt(u64 n) {
  u64 r = (u64)std::sqrt((double)n);
  while ((u128)r * r > n) --r;
  while ((u128)(r + 1) * (r + 1) <= n) ++r;
  return r;
}
[[gnu::always_inline]] inline u128 tri(u64 a) { return (u128)a * (a + 1) / 2; }
inline u128 sigma_sum(u64 n) {
  if (n == 0) return 0;
  const u64 x1 = isqrt(n), ymax = n / (x1 + 1);
  u128 s = 0;
  for (u64 x = 1; x <= x1; ++x) s += (u128)x * (n / x);
  for (u64 y = 1; y <= ymax; ++y) s += tri(n / y) - tri(x1);
  return s;
}
}
inline unsigned long long run(unsigned long long x, unsigned long long y) {
  return (unsigned long long)(p2424_ref::sigma_sum(y) - p2424_ref::sigma_sum(x - 1));
}
