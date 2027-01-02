#pragma once
// NeoLibrary の FactorialLarge (neo/base/core/nt/factorial_large.hpp) を B = 2^15 で使う。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/factorial_large.hpp"
#include "neo/base/core/convolve/ntt.hpp"
inline std::vector<unsigned> run(const std::vector<unsigned> &ns) {
  using Z = ZMod<998244353>;
  const FactorialLarge<Z> f(15);
  std::vector<unsigned> ans;
  ans.reserve(ns.size());
  for (unsigned n : ns) ans.push_back(f.fact(n).val());
  return ans;
}
