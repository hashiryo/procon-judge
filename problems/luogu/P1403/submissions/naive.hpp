#pragma once
#include <cmath>
// O(√n) の素朴な提出。D(n) = 2 Σ_{k<=√n} ⌊n/k⌋ - ⌊√n⌋²。n <= 10^6 では √n <= 1000。
inline unsigned long long run(unsigned long long n) {
  unsigned long long r = (unsigned long long)std::sqrt((double)n);
  while ((unsigned __int128)r * r > n) --r;
  while ((unsigned __int128)(r + 1) * (r + 1) <= n) ++r;
  unsigned __int128 s = 0;
  for (unsigned long long k = 1; k <= r; ++k) s += n / k;
  return (unsigned long long)(2 * s - (unsigned __int128)r * r);
}
