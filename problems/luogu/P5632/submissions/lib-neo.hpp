#pragma once
// NeoLibrary の global_min_cut で答える。
#include "neo/algo/optimize/cut/global_min_cut.hpp"
#include "neo/base/core/graph/EdgeList.hpp"

struct Solver {
  int n;
  const vector<array<i64, 3>> &e;
  Solver(int n, const vector<array<i64, 3>> &e) : n(n), e(e) {}
  i64 run() {
    EdgeList es(n);
    vector<i64> w;
    es.es.reserve(e.size()), w.reserve(e.size());
    for (auto &[u, v, c] : e) es.add_edge((int)u, (int)v), w.push_back(c);
    return global_min_cut(n, es.es, w);
  }
};
