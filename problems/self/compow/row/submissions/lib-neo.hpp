#pragma once
// NeoLibrary の compositional_power (noya2 の解説の第 4〜7 章。線形化の Newton、Seed、Flow、Lift、復元)。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/compositional_power.hpp"
inline std::vector<unsigned> run(int n, unsigned long long k, const std::vector<unsigned>& f) {
  using Z = ZMod<998244353>;
  std::vector<Z> g(n);
  for (int i = 0; i < n; ++i) g[i] = Z::raw(f[i]);
  const std::vector<Z> r = compositional_power(g, k, n);
  std::vector<unsigned> res(n);
  for (int i = 0; i < n; ++i) res[i] = r[i].val();
  return res;
}
