#pragma once
// NeoLibrary の BinomialCoefficient (neo/algo/compute/nt/BinomialCoefficient.hpp) を法 999983 で使う。
#include <vector>
#include "neo/algo/compute/nt/BinomialCoefficient.hpp"
inline std::vector<unsigned> run(const std::vector<unsigned> &ns, const std::vector<unsigned> &rs) {
  const BinomialCoefficient bc(999983);
  std::vector<unsigned> ans;
  ans.reserve(ns.size());
  for (size_t i = 0; i < ns.size(); ++i) ans.push_back((unsigned)bc.nCr(ns[i], rs[i]));
  return ans;
}
