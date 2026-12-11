#pragma once
#include <cmath>
#include <vector>
// 突き合わせ用の O(√N) の実装。双曲線 xy <= n の対称性で、Σσ(n) = Σ_{x<=n} x⌊n/x⌋ を
// O(√n) に出す。x1 = ⌊√n⌋、ymax = ⌊n/(x1+1)⌋ として、
//   Σ_{x<=n} x⌊n/x⌋ = Σ_{x<=x1} x⌊n/x⌋ + Σ_{y<=ymax} (T(⌊n/y⌋) - T(x1))
// を使う (T は三角数)。N < 2^63、答えは 128 bit。N = 2^63-1 で 6.6 秒ほど (手元の M2)。
// 参照実装 (submissions/reference.hpp) は凸包法に替えたので、別の考え方の実装として
// pj testdata crosscheck の --brute に渡し、重いケースの出力を確かめる。seed 1000 以上
// (N <= 10^5) は brute.hpp が受け持つ。
namespace afs3_sqrt {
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
inline std::vector<unsigned __int128> run(const std::vector<unsigned long long> &ns) {
  std::vector<unsigned __int128> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i)
    r[i] = afs3_sqrt::sigma_sum(ns[i]) - afs3_sqrt::tri(ns[i]);
  return r;
}
