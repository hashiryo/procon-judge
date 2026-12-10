#pragma once
// NeoLibrary の block_cut_tree (neo/algo/decide/graph/block_cut_tree.hpp) で関節点を求める。
#include <array>
#include <vector>
#include "neo/algo/decide/graph/block_cut_tree.hpp"
#include "neo/base/core/graph/adjacency.hpp"

struct Solver {
  int n;
  std::vector<std::array<int, 2>> es;
  CSR<int> adj;
  Solver(int n_, const std::vector<std::array<int, 2>> &edges) : n(n_), es(edges) {}
  void run() {
    const auto bct = block_cut_tree(n, es);
    adj = adjacency_vertex(bct.n, bct.es, Dir::both);
  }
  std::vector<int> answer() const {
    std::vector<int> res;
    for (int v = 0; v < n; ++v)
      if (adj[v].size() > 1) res.push_back(v);
    return res;
  }
};
