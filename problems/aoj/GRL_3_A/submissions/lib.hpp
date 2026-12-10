#pragma once
// 今の Library の block_cut_tree (mylib/graph/block_cut_tree.hpp) で関節点を求める。
#include <array>
#include <cstddef>
#include <vector>
#include "mylib/graph/Graph.hpp"
#include "mylib/graph/block_cut_tree.hpp"

struct Solver {
  int n;
  Graph g;
  CSRArray<int> adj;
  Solver(int n_, const std::vector<std::array<int, 2>> &edges) : n(n_), g(n_, edges.size()) {
    for (std::size_t i = 0; i < edges.size(); ++i) g[i] = Edge(edges[i][0], edges[i][1]);
  }
  void run() { adj = block_cut_tree(g).adjacency_vertex(0); }
  std::vector<int> answer() const {
    std::vector<int> res;
    for (int v = 0; v < n; ++v)
      if (adj[v].size() > 1) res.push_back(v);
    return res;
  }
};
