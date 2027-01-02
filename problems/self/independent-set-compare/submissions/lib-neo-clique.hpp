#pragma once
// NeoLibrary の clique.hpp の max_clique を補グラフに使う。補グラフのクリークが元のグラフの独立集合。
#include <array>
#include <vector>
#include "neo/algo/optimize/clique/clique.hpp"
inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>> &es) {
  std::vector<std::vector<char>> adj(n, std::vector<char>(n, 0));
  for (auto [u, v] : es) {
    if (u == v) continue;
    adj[u][v] = adj[v][u] = 1;
  }
  std::vector<std::array<int, 2>> comp;
  for (int i = 0; i < n; ++i)
    for (int j = i + 1; j < n; ++j)
      if (!adj[i][j]) comp.push_back({i, j});
  return max_clique(n, comp);
}
