#pragma once
// NeoLibrary の labeled_graph_count (neo/algo/count/graph/labeled_graph_count.hpp)。
// 指数型母関数 G(x) = Σ 2^(i(i-1)/2) x^i / i! の log を fps::log で取る。
#include <vector>

#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/algo/count/graph/labeled_graph_count.hpp"

inline std::vector<unsigned> run(int n) {
  using Mint = ZMod<998244353>;
  const auto c = connected_labeled_graph_counts<Mint>(n);
  std::vector<unsigned> r(n);
  for (int i = 1; i <= n; ++i) r[i - 1] = c[i].val();
  return r;
}
