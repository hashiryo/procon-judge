#pragma once
#include "neo/algo/count/nt/divisor_count_sum.hpp"
// NeoLibrary の divisor_count_sum (凸包法、O(n^{1/3} log n)) を 2 回呼ぶだけの提出。
inline unsigned long long run(unsigned long long l, unsigned long long r) {
  const unsigned __int128 dr = divisor_count_sum(r), dl = divisor_count_sum(l - 1);
  return (unsigned long long)((dr - dl) % 998244353);
}
