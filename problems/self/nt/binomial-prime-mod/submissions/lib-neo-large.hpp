#pragma once
// NeoLibrary の FactorialLarge (neo/base/core/nt/factorial_large.hpp) を B = 2^10 で使い、nCr を 3 つの fact で求める。
// 法 999983 は NTT に使える素数ではないので、畳み込みの核は多素数の CRT (crt.hpp) にする。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/factorial_large.hpp"
#include "neo/base/core/convolve/crt.hpp"
inline std::vector<unsigned> run(const std::vector<unsigned> &ns, const std::vector<unsigned> &rs) {
  using Z = ZMod<999983>;
  const FactorialLarge<Z> f(10);
  std::vector<unsigned> ans;
  ans.reserve(ns.size());
  for (size_t i = 0; i < ns.size(); ++i) {
    const unsigned n = ns[i], r = rs[i];
    const Z num = f.fact(n);
    const Z den = f.fact(r) * f.fact(n - r);
    ans.push_back((num * den.inv()).val());
  }
  return ans;
}
