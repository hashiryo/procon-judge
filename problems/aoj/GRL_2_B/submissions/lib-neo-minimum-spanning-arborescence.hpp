#pragma once
// lib-minimum-spanning-arborescence.hpp の Graph と minimum_spanning_aborescence を NeoLibrary のものにした。
// 辺は EdgeList に積み、辺の並びと辺の番号で引く重みの並びを minimum_spanning_arborescence に渡す。
#include "pj.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/algo/optimize/spanning/minimum_spanning_arborescence.hpp"

struct Solver {
  int n, root;
  vector<array<i64, 3>> edges;
  i64 ans = 0;

  Solver(int n, int root, const vector<array<i64, 3>> &edges)
      : n(n), root(root), edges(edges) {}

  void run() {
    EdgeList g(n);
    vector<i64> w;
    w.reserve(edges.size());
    for (auto &e : edges) g.add_edge((int)e[0], (int)e[1]), w.push_back(e[2]);
    ans = minimum_spanning_arborescence(n, g.es, w, root).first;
  }

  i64 answer() const { return ans; }
};
