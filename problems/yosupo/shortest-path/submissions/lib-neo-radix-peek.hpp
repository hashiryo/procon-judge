#pragma once
// 非負の重みの有向最短路 (Library Checker の shortest_path)。ハーネスの口は base.cpp のとおり。
// lib-neo-radix.hpp に、RadixHeap の const の peek() で次に取り出す頂点を先に読み、その頂点で
// 最初に触る所を __builtin_prefetch で温める形を足したもの。アルゴリズムと答えは同じ。
// 隣接は CSR にし、重みは辺の番号の配列ではなく、CSR の並びに写した配列 wt から引く (従属の読み込みを 1 回減らす)。
#include "pj.hpp"
#include "neo/base/ds/set/RadixHeap.hpp"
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
    RadixHeap<unsigned long long, int> h;
    d[s]= 0, h.push(0, s);
    while(!h.empty()) {
      const auto [dv, v]= h.pop();
      if(dv != d[v]) continue;
      // 次に取り出す頂点を先に読み、その頂点で最初に触る所 (距離と、隣接の範囲と最初の辺) を温める。
      // このあと push すると peek の当ては外れうるが、外れても先読みが無駄になるだけで答えは変わらない。
      // peek() は、桶 0 が空だと次に選ばれる桶を走査する (次の pull でも同じ走査をする)。
      if(!h.empty()) {
        const int pv= h.peek();
        __builtin_prefetch(&d[pv], 0, 3);
        __builtin_prefetch(&start[pv], 0, 3);
        __builtin_prefetch(&start[pv + 1], 0, 3);
        if(const int e= start[pv]; e < (int)to.size())
          __builtin_prefetch(&to[e], 0, 3), __builtin_prefetch(&wt[e], 0, 3);
      }
      for(int k= start[v]; k < start[v + 1]; ++k) {
        const int u= to[k];
        const unsigned long long nd= dv + wt[k];
        if(nd < d[u]) d[u]= nd, par[u]= v, h.push(nd, u);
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
