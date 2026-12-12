#pragma once
#include "neo/algo/count/nt/sigma_sum.hpp"

// NeoLibrary の sigma_sum (格子点の凸包をたどる O(n^{1/3} log n)、n < 2^63) を呼ぶ提出。
// Σ_{i=1}^{n} σ(i) を 128 bit で受け、10^9+7 で割った余りを返す。
inline unsigned long long run(unsigned long long n) {
  return (unsigned long long)(sigma_sum(n) % 1000000007);
}
