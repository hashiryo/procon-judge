#pragma once
// NeoLibrary の CompositionalPower を使う。row (noya2 の解説の第 4〜7 章) と col (応用 1) で
// 座標 J などの前処理を 1 回で済ませる。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/compositional_power.hpp"
inline std::vector<unsigned> run(int n, unsigned long long k, const std::vector<unsigned>& f) {
  using Z = ZMod<998244353>;
  std::vector<Z> g(n);
  for (int i = 0; i < n; ++i) g[i] = Z::raw(f[i]);
  const CompositionalPower<Z> cp(g, n);
  const std::vector<Z> row = cp.power(k);
  const std::vector<Z> col = cp.column(k);
  std::vector<unsigned> res(2 * n);
  for (int i = 0; i < n; ++i) res[i] = row[i].val(), res[n + i] = col[i].val();
  return res;
}
