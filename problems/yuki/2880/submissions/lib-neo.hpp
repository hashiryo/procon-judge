#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/divisor_transform.hpp"

// NeoLibrary の divisor_zeta を使う提出。D(k) = Σ_{d | k, d <= m} d は、a[d] = d (d <= m)、
// それ以外 0 の配列に divisor_zeta (g(n) = Σ_{d|n} a(d)) を掛けると作れる。f(x) = Σ_{i=1}^{m} (x mod i)
// は、i が x + 1 を割るときだけ 1 歩の増分が 1 から 2 - i に変わるので、
//   f(1) = m - 1,  f(x+1) = f(x) + m - D(x+1)
// で x = 1..n のすべてが出る。その最大を返す。手間は O(n log log n)。
inline unsigned long long run(unsigned long long n, unsigned long long m) {
  using u64 = unsigned long long;
  std::vector<u64> a(n + 1, 0);
  const u64 lim = std::min(n, m);
  for (u64 d = 1; d <= lim; ++d) a[d] = d;
  divisor_zeta(a);
  u64 f = m - 1, best = f;  // f(1) = m - 1
  for (u64 x = 2; x <= n; ++x) {
    f += m - a[x];
    if (f > best) best = f;
  }
  return best;
}
