#pragma once
#include <cmath>
#include <vector>
// O(√n) の素朴な提出。双曲線の対称性で D(n) = 2 Σ_{k<=√n} ⌊n/k⌋ - ⌊√n⌋²。
// N = 2^63-1 では √n = 3.0×10^9 回の割り算になり、15 秒の制限には収まらない見込み。
inline unsigned __int128 sp26073_divsum_sqrt(unsigned long long n) {
  unsigned long long r = (unsigned long long)std::sqrt((double)n);
  while ((unsigned __int128)r * r > n) --r;
  while ((unsigned __int128)(r + 1) * (r + 1) <= n) ++r;
  unsigned __int128 s = 0;
  for (unsigned long long k = 1; k <= r; ++k) s += n / k;
  return 2 * s - (unsigned __int128)r * r;
}
inline std::vector<unsigned __int128> run(const std::vector<unsigned long long> &ns) {
  std::vector<unsigned __int128> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i) r[i] = sp26073_divsum_sqrt(ns[i]);
  return r;
}
