#pragma once
// NeoLibrary の discrete_log (neo/algo/compute/nt/discrete_log.hpp) で、問いごとに g^x ≡ a (mod p) を解く。
#include <vector>
#include "neo/algo/compute/nt/discrete_log.hpp"
inline std::vector<long long> run(unsigned p, unsigned g, const std::vector<unsigned> &qs) {
  std::vector<long long> ans;
  ans.reserve(qs.size());
  for (unsigned a : qs) ans.push_back(discrete_log(g, a, p));
  return ans;
}
