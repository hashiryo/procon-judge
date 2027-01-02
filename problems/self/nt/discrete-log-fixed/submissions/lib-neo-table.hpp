#pragma once
// NeoLibrary の DiscreteLogTable (neo/algo/compute/nt/DiscreteLogTable.hpp) で、法と原始根を固定して表を作り、引く。
#include <vector>
#include "neo/algo/compute/nt/DiscreteLogTable.hpp"
inline std::vector<long long> run(unsigned p, unsigned g, const std::vector<unsigned> &qs) {
  const DiscreteLogTable D(p, g);
  std::vector<long long> ans;
  ans.reserve(qs.size());
  for (unsigned a : qs) ans.push_back(D(a));
  return ans;
}
