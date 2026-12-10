#pragma once
#include <vector>
#include "neo/algo/count/nt/divisor_count_sum.hpp"
// NeoLibrary の divisor_count_sum (凸包法、O(n^{1/3} log n)) を呼ぶだけの提出。
inline std::vector<unsigned __int128> run(const std::vector<unsigned long long> &ns) {
  std::vector<unsigned __int128> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i) r[i] = divisor_count_sum(ns[i]);
  return r;
}
