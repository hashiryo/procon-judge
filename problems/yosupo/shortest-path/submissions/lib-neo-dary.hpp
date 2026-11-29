#pragma once
// 非負の重みの有向最短路 (Library Checker の shortest_path)。ハーネスの口は base.cpp のとおり。
// 隣接は CSR にし、重みは辺の番号の配列ではなく、CSR の並びに写した配列 wt から引く (従属の読み込みを 1 回減らす)。
// Dijkstra の本体は dijkstra_dary4 と同じで、ヒープだけを NeoLibrary の DaryHeap (neo/base/ds/set/DaryHeap.hpp) に
// 差し替えたもの。口は push_or_decrease(v, key) と pop() で、試作の dary_heap.hpp と同じ。
#include "pj.hpp"
#include "neo/base/ds/set/DaryHeap.hpp"
struct Solver {
  int n, s, t;
  vector<int> start, to, par;
  vector<unsigned long long> wt;
  bool reached= false;
  unsigned long long dist_= 0;
  vector<int> pathv;

  Solver(int n_, int s_, int t_, const vector<int>& a, const vector<int>& b, const vector<long long>& c)
      : n(n_), s(s_), t(t_) {
    const int m= (int)a.size();
    start.assign(n + 1, 0);
    for(int i= 0; i < m; ++i) ++start[a[i] + 1];
    for(int v= 0; v < n; ++v) start[v + 1]+= start[v];
    to.resize(m), wt.resize(m);
    vector<int> cur(start.begin(), start.end() - 1);
    for(int i= 0; i < m; ++i) {
      const int p= cur[a[i]]++;
      to[p]= b[i], wt[p]= (unsigned long long)c[i];
    }
  }

  void run() {
    const unsigned long long INF= ~0ULL;
    vector<unsigned long long> d(n, INF);
    par.assign(n, -1);
    DaryHeap<unsigned long long, 4> h(n);
    d[s]= 0, h.push_or_decrease(s, 0);
    while(!h.empty()) {
      const auto [dv, v]= h.pop();
      if(dv != d[v]) continue;
      for(int k= start[v]; k < start[v + 1]; ++k) {
        const int u= to[k];
        const unsigned long long nd= dv + wt[k];
        if(nd < d[u]) d[u]= nd, par[u]= v, h.push_or_decrease(u, nd);
      }
    }
    pathv.clear();
    reached= d[t] != INF;
    if(!reached) return;
    dist_= d[t];
    for(int v= t; v != s; v= par[v]) pathv.push_back(v);
    pathv.push_back(s);
    reverse(pathv.begin(), pathv.end());
  }
  bool ok() const { return reached; }
  long long weight() const { return (long long)dist_; }
  const vector<int>& path() const { return pathv; }
};
