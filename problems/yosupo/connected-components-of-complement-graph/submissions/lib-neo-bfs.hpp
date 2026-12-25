#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>
#include "pj.hpp"
#include "neo/algo/decide/graph/complement_bfs.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/core/graph/adjacency.hpp"
// 補グラフの連結成分。元のグラフの隣接は構築の計測区間の外で adjacency_vertex で組む。
// 走査は NeoLibrary の complement_graph_components (補グラフの幅優先探索) を使う。
struct Solver {
  int n;
  CSR<int> adj;
  std::vector<std::vector<int>> comps;

  Solver(int n_, const std::vector<int> &a, const std::vector<int> &b) : n(n_) {
    EdgeList g(n_);
    g.es.reserve(a.size());
    for (std::size_t i = 0; i < a.size(); ++i) g.add_edge(a[i], b[i]);
    adj = adjacency_vertex(n, g.es, Dir::both);
  }

  void run() {
    const std::vector<int> comp = complement_graph_components(adj);
    int k = 0;
    for (int c : comp) k = std::max(k, c + 1);
    comps.assign(k, {});
    for (int v = 0; v < n; ++v) comps[comp[v]].push_back(v);
  }

  const std::vector<std::vector<int>> &components() const { return comps; }
};
