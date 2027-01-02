#pragma once
// NeoLibrary の Factorial (neo/base/core/nt/factorial.hpp) を法 999983 で使う。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/factorial.hpp"
inline std::vector<unsigned> run(const std::vector<unsigned> &ns, const std::vector<unsigned> &rs) {
  using Z = ZMod<999983>;
  Factorial<Z> f;
  std::vector<unsigned> ans;
  ans.reserve(ns.size());
  for (size_t i = 0; i < ns.size(); ++i) ans.push_back(f.nCr((int)ns[i], (int)rs[i]).val());
  return ans;
}
