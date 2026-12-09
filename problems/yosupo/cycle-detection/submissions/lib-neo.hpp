#pragma once
#include <utility>
#include "pj.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/core/graph/adjacency.hpp"
// 有向グラフの閉路を 1 つ見つける。隣接は NeoLibrary の adjacency_arc (辺の向きは forward) で組み、
// 深さ優先の走査は提出の中に書く。いま道の上にある頂点 (未訪問でなく、まだ戻っていない頂点) へ戻る辺を
// 見つけたら、その頂点から今の頂点までの木の辺を逆順に並べ、最後にその辺を足す。
struct Solver {
  int n;
  CSR<Arc> adj;
  std::vector<int> cyc;

  Solver(int n_, const std::vector<int> &u, const std::vector<int> &v) : n(n_) {
    EdgeList g(n_);
    g.es.reserve(u.size());
    for (std::size_t i = 0; i < u.size(); ++i) g.add_edge(u[i], v[i]);
    adj = adjacency_arc(n, g.es, Dir::forward);
  }

  void run() {
    cyc.clear();
    std::vector<signed char> col(n, 0);  // 0 未訪問、1 道の上、2 済み
    std::vector<int> vs, es, it;         // DFS の道 (頂点、その頂点に入る辺、次に見る辺)
    vs.reserve(n), es.reserve(n), it.reserve(n);
    for (int s = 0; s < n; ++s) {
      if (col[s]) continue;
      col[s] = 1;
      vs.push_back(s), es.push_back(-1), it.push_back(0);
      while (!vs.empty()) {
        const int x = vs.back();
        const auto ar = adj[x];
        int &e = it.back();
        if (e == (int)ar.size()) {
          col[x] = 2;
          vs.pop_back(), es.pop_back(), it.pop_back();
          continue;
        }
        const Arc a = ar[e++];
        const int y = a.to;
        if (col[y] == 2) continue;
        if (col[y] == 1) {
          // y から x までの道の辺を逆順に並べ、最後に a.id を足す。
          cyc.clear();
          for (int t = (int)vs.size() - 1; t >= 0 && vs[t] != y; --t) cyc.push_back(es[t]);
          for (int i = 0, j = (int)cyc.size() - 1; i < j; ++i, --j) std::swap(cyc[i], cyc[j]);
          cyc.push_back(a.id);
          return;
        }
        col[y] = 1;
        vs.push_back(y), es.push_back(a.id), it.push_back(0);
      }
    }
  }

  const std::vector<int> &cycle() const { return cyc; }
};
