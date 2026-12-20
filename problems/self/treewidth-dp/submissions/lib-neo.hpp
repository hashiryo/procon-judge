#pragma once
#include <algorithm>
#include <array>
#include <utility>
#include <vector>
#include "neo/algo/count/graph/treewidth_dp.hpp"

// 入力の木分解を TreeDecompositionWidth2 に詰め、NeoLibrary の 2 つの口を呼ぶ。
inline std::pair<int, int> solve(int n, const std::vector<std::array<int, 2>> &es, int c,
                                 const std::vector<int> &bag_start,
                                 const std::vector<int> &bag_vertex,
                                 const std::vector<std::array<int, 2>> &tree_edges) {
  using Z = ZMod<998244353>;
  TreeDecompositionWidth2 td;
  int width = 0;
  for (int u = 0; u < n; ++u) width = std::max(width, bag_start[u + 1] - bag_start[u] - 1);
  td.width = width;
  td.root = n > 0 ? 0 : -1;
  td.start = bag_start;
  td.vertex = bag_vertex;
  td.tree_edge = tree_edges;
  const Z ind = count_independent_sets_width2<Z>(td, es);
  const Z col = count_colorings_width2<Z>(td, es, c);
  return {int(ind.val()), int(col.val())};
}
