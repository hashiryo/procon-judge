#pragma once
#include <cmath>
// O(√n) の素朴な提出。D(x) = 2 Σ_{k<=√x} ⌊x/k⌋ - ⌊√x⌋² を 2 回呼んで差を取る。
// r = 1.6×10^14 で √r = 1.3×10^7 回の割り算が 2 回で、1 秒の制限に収まる見込み。
inline unsigned __int128 p3935_divsum_sqrt(unsigned long long n) {
  unsigned long long r = (unsigned long long)std::sqrt((double)n);
  while ((unsigned __int128)r * r > n) --r;
  while ((unsigned __int128)(r + 1) * (r + 1) <= n) ++r;
  unsigned __int128 s = 0;
  for (unsigned long long k = 1; k <= r; ++k) s += n / k;
  return 2 * s - (unsigned __int128)r * r;
}
inline unsigned long long run(unsigned long long l, unsigned long long r) {
  const unsigned __int128 dr = p3935_divsum_sqrt(r), dl = p3935_divsum_sqrt(l - 1);
  return (unsigned long long)((dr - dl) % 998244353);
}
