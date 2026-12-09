#pragma once
// NeoLibrary の gomory_hu (neo/algo/optimize/flow/gomory_hu.hpp) で木を作り、親と重みの列を木の辺の列にする。
#include "pj.hpp"
#include "neo/algo/optimize/flow/gomory_hu.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
struct Solver {
  int n;
  const vector<array<i64, 3>> &edges;
  vector<array<i64, 3>> res;
  Solver(int n, const vector<array<i64, 3>> &edges) : n(n), edges(edges) {}
  void run() {
    EdgeList es(n);
    vector<i64> w;
    es.es.reserve(edges.size()), w.reserve(edges.size());
    for (size_t i = 0; i < edges.size(); ++i) es.add_edge((int)edges[i][0], (int)edges[i][1]), w.push_back(edges[i][2]);
    auto g = gomory_hu(n, es.es, w);
    res.resize(max(n - 1, 0));
    for (int v = 1; v < n; ++v) res[v - 1] = {v, g.parent[v], g.weight[v]};
  }
  const vector<array<i64, 3>> &tree() const { return res; }
};
