#pragma once
// NeoLibrary の compositional_power (row、noya2 の解説の第 4〜7 章) と
// compositional_power_column (col、応用 1) を使う。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/compositional_power.hpp"
inline std::vector<unsigned> run(int n, unsigned long long k, const std::vector<unsigned>& f) {
  using Z = ZMod<998244353>;
  std::vector<Z> g(n);
  for (int i = 0; i < n; ++i) g[i] = Z::raw(f[i]);
  const std::vector<Z> row = compositional_power(g, k, n);
  const std::vector<Z> col = compositional_power_column(g, k, n);
  std::vector<unsigned> res(2 * n);
  for (int i = 0; i < n; ++i) res[i] = row[i].val(), res[n + i] = col[i].val();
  return res;
}
