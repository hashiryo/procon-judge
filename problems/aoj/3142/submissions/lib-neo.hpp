#pragma once
#include <algorithm>
#include "neo/algo/compute/graph/incidence_matrix_equation.hpp"
#include "neo/base/ds/set/PotentializedUnionFind.hpp"

// 木の接続行列の連立方程式を解いて各辺の値を出し、重み付き Union-Find で
// ポテンシャルに積み直す。Union-Find は NeoLibrary の経路圧縮つきの型を使う。
struct Solver {
  int n;
  vector<array<int, 2>> edges;
  vector<i64> d;
  i64 ans = 0;

  Solver(int n, const vector<array<int, 2>> &edges, const vector<i64> &d)
      : n(n), edges(edges), d(d) {}

  void run() {
    auto sol = incidence_matrix_equation(n, edges, d);
    PotentializedUnionFind<i64> uf(n);
    for (int i = 0; i < n - 1; ++i) {
      auto [u, v] = edges[i];
      uf.unite(v, u, sol[i]);
    }
    // ポテンシャルは定数のずれを持つので、いちばん低いところを 0 に寄せる。
    i64 sum = 0, lo = 0;
    for (int i = 0; i < n; ++i) {
      i64 p = uf.potential(i);
      sum += p, lo = std::min(lo, p);
    }
    ans = sum - lo * n;
  }

  i64 answer() const { return ans; }
};
