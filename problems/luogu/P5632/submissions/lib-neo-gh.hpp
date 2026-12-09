#pragma once
// 全域最小カットの口は NeoLibrary に無いので、NeoLibrary の gomory_hu で Gomory-Hu 木を作り、木の辺の重みの最小を答える
// (全域最小カットは、どこかの 2 頂点の最小カットなので、木のどこかの辺の重みに等しい)。
#include "neo/algo/optimize/flow/gomory_hu.hpp"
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
    const auto t = gomory_hu(n, es.es, w);
    i64 best = -1;
    for (int v = 1; v < n; ++v)
      if (best < 0 || t.weight[v] < best) best = t.weight[v];
    return best < 0 ? 0 : best;
  }
};
