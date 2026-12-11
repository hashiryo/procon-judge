#pragma once
#include "neo/algo/count/nt/sigma_sum.hpp"
// NeoLibrary の sigma_sum (neo/algo/count/nt/sigma_sum.hpp) で Σσ(n) = Σ_{i<=n} σ(i) を
// O(n^{1/3} log n) に出し、Σ_{i=X}^{Y} σ(i) = Σσ(Y) - Σσ(X-1) を返す。
// Y <= 2×10^9 < 2^63 で、答えは 2^63 に収まる。
inline unsigned long long run(unsigned long long x, unsigned long long y) {
  return (unsigned long long)(sigma_sum(y) - sigma_sum(x - 1));
}
