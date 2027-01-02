#pragma once
// NeoLibrary の factorial_mod_prime_power (neo/base/core/nt/factorial_mod_prime_power.hpp) を素数の法 (e = 1) で使う。
#include <vector>
#include "neo/base/core/nt/factorial_mod_prime_power.hpp"
inline std::vector<unsigned> run(const std::vector<unsigned> &ns) {
  std::vector<unsigned> ans;
  ans.reserve(ns.size());
  for (unsigned n : ns) ans.push_back((unsigned)factorial_mod_prime_power(n, 998244353, 1));
  return ans;
}
