#pragma once
#include <algorithm>
#include "neo/base/core/nt/multiplicative_table.hpp"

// NeoLibrary の mobius_table で、互いに素な組の個数を Σ μ(d) (⌊R/d⌋ - ⌊(L-1)/d⌋)^2 で出す。
// G = 範囲の全組 - 互いに素な組 (gcd != 1 の組)、S = x | y で x < y、x >= 2 の組、
// D = x = y >= 2 の組とすると、答えは G - 2S - D。x | y の組は gcd != 1 のうち
// x/g = 1 になる組で、x = y は x | y と y | x の両方に数えられるので、この形で重なりが消える。
inline unsigned long long run(int l, int r) {
  const auto mu = mobius_table<int>(r);
  long long coprime = 0;
  for (int d = 1; d <= r; ++d) {
    if (!mu[d]) continue;
    const long long c = r / d - (l - 1) / d;
    coprime += (long long)mu[d] * c * c;
  }
  const long long total = (long long)(r - l + 1) * (r - l + 1);
  const long long g = total - coprime;
  long long s = 0;
  for (int x = std::max(l, 2); x <= r; ++x) {
    const int k0 = std::max(2, (l + x - 1) / x), k1 = r / x;
    if (k0 <= k1) s += k1 - k0 + 1;
  }
  const long long d = std::max(0, r - std::max(l, 2) + 1);
  return (unsigned long long)(g - 2 * s - d);
}
