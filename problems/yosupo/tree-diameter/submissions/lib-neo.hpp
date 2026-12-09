#pragma once
#include <algorithm>
#include "pj.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/core/graph/adjacency.hpp"
// 木の直径。隣接は NeoLibrary の adjacency_arc (both) で組み、重みは辺の番号で引く別の配列に持つ。
// 頂点 0 から最も遠い頂点 u を求め、u から最も遠い頂点 v までを直径とする。2 回の幅優先と、
// 親をたどる経路の復元は提出の中に書く (NeoLibrary の木の型には直径を返す口が無い)。
struct Solver {
  int n;
  CSR<Arc> adj;
  std::vector<long long> c;
  long long best = 0;
  std::vector<int> pathv;

  Solver(int n_, const std::vector<int> &a, const std::vector<int> &b,
         const std::vector<long long> &c_)
      : n(n_), c(c_) {
    EdgeList g(n_);
    g.es.reserve(a.size());
    for (std::size_t i = 0; i < a.size(); ++i) g.add_edge(a[i], b[i]);
    adj = adjacency_arc(n, g.es, Dir::both);
  }

  // s から最も遠い頂点と、その距離。parent をたどれるように par も返す。
  int bfs(int s, std::vector<long long> &dist, std::vector<int> &par) const {
    dist.assign(n, -1);
    par.assign(n, -1);
    std::vector<int> q;
    q.reserve(n);
    q.push_back(s);
    dist[s] = 0;
    int far = s;
    for (std::size_t qi = 0; qi < q.size(); ++qi) {
      const int v = q[qi];
      if (dist[v] > dist[far]) far = v;
      for (const Arc &e : adj[v]) {
        if (dist[e.to] >= 0) continue;
        dist[e.to] = dist[v] + c[e.id];
        par[e.to] = v;
        q.push_back(e.to);
      }
    }
    return far;
  }

  void run() {
    std::vector<long long> d;
    std::vector<int> p;
    const int u = bfs(0, d, p);
    const int v = bfs(u, d, p);
    best = d[v];
    pathv.clear();
    for (int x = v; x != -1; x = p[x]) pathv.push_back(x);
    std::reverse(pathv.begin(), pathv.end());
  }

  long long weight() const { return best; }
  const std::vector<int> &path() const { return pathv; }
};
