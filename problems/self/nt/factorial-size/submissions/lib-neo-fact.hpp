#pragma once
// NeoLibrary の Factorial (neo/base/core/nt/factorial.hpp) を法 998244353 で使う。表は必要になった n まで延びる。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/factorial.hpp"
inline std::vector<unsigned> run(const std::vector<unsigned> &ns) {
  using Z = ZMod<998244353>;
  Factorial<Z> f;
  std::vector<unsigned> ans;
  ans.reserve(ns.size());
  for (unsigned n : ns) ans.push_back(f.fact((int)n).val());
  return ans;
}
