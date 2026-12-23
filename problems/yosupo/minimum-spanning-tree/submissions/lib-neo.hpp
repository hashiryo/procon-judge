#pragma once
#include "pj.hpp"
#include "neo/base/core/util/radix_sort.hpp"
#include "neo/base/ds/set/UnionFind.hpp"
// 無向の最小全域木を Kruskal で解く。MST の算法は NeoLibrary に閉じ込めないと決めているので、
// 重みの小さい順に辺を並べて、両端が別の成分なら採る、という走査は提出の中に書く。
// 並べ替えは NeoLibrary の radix_sort で、端点と番号を付けたまま動かす。合併は UnionFind で行う。
struct Solver {
  struct Edge {
    int c, u, v, id;  // 重みは 10^9 まで
  };
  int n;
  std::vector<Edge> es;
  std::vector<int> chosen;
  long long w = 0;

  Solver(int n_, std::vector<int> a, std::vector<int> b, std::vector<long long> c) : n(n_), es(a.size()) {
    for (int i = 0; i < (int)es.size(); ++i) es[i] = {(int)c[i], a[i], b[i], i};
  }

  void run() {
    radix_sort(es, [](const Edge &e) { return e.c; });
    UnionFind uf(n);
    chosen.clear();
    chosen.reserve(n > 0 ? n - 1 : 0);
    w = 0;
    for (const Edge &e : es) {
      if (!uf.unite(e.u, e.v)) continue;
      chosen.push_back(e.id);
      w += e.c;
      if ((int)chosen.size() == n - 1) break;
    }
  }

  long long weight() const { return w; }
  const std::vector<int> &edges() const { return chosen; }
};
