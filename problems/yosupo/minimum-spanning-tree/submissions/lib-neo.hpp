#pragma once
#include <algorithm>
#include <numeric>
#include "pj.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/ds/set/UnionFind.hpp"
// 無向の最小全域木を Kruskal で解く。辺は NeoLibrary の EdgeList に入れ、合併は UnionFind で行う。
// MST の算法は NeoLibrary に閉じ込めないと決めているので、重みの小さい順に辺を並べて
// 両端が別の成分なら採る、という走査は提出の中に書く。
// EdgeList は重みを持たないので、重みは辺の番号で引く別の配列に持つ。
struct Solver {
  int n;
  EdgeList g;
  std::vector<long long> c;
  std::vector<int> ord, chosen;
  long long w = 0;

  Solver(int n_, std::vector<int> a, std::vector<int> b, std::vector<long long> c_)
      : n(n_), g(n_), c(std::move(c_)) {
    const int m = (int)a.size();
    g.es.reserve(m);
    for (int i = 0; i < m; ++i) g.add_edge(a[i], b[i]);
  }

  void run() {
    const int m = (int)g.es.size();
    ord.resize(m);
    std::iota(ord.begin(), ord.end(), 0);
    std::sort(ord.begin(), ord.end(), [&](int x, int y) { return c[x] < c[y]; });
    UnionFind uf(n);
    chosen.clear();
    chosen.reserve(n > 0 ? n - 1 : 0);
    w = 0;
    for (int i = 0; i < m && (int)chosen.size() < n - 1; ++i) {
      const int e = ord[i];
      if (!uf.unite(g.es[e].u, g.es[e].v)) continue;
      chosen.push_back(e);
      w += c[e];
    }
  }

  long long weight() const { return w; }
  const std::vector<int> &edges() const { return chosen; }
};
