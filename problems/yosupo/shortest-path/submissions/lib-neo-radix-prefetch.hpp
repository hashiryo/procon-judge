#pragma once
// 非負の重みの有向最短路 (Library Checker の shortest_path)。ハーネスの口は base.cpp のとおり。
// lib-neo-radix.hpp に、緩和で改善した頂点の隣接の頭を先読みする形を足したもの。アルゴリズムと答えは同じ。
// 押した頂点 u はしばらくしてから取り出されるので、その間に start[u]、start[u+1]、to[start[u]]、wt[start[u]] を
// 温めておくと、取り出したときの範囲と最初の辺の読み込みが待たない (鎖の形のグラフでよく効く)。
// 出次数が 8 より多い頂点からは先読みしない。辺のループが長いと、改善のたびの先読みの命令と
// 読み込みが、省ける待ちを上回る (星形の中心、killer の重い頂点)。
// RadixHeap の const の peek() は使わない。桶 0 が空だと次に選ばれる桶を走査するので、spfa_killer_00 では
// 1 回平均 2237 個を走査し、peek を使う版は 4.4 倍遅くなっていた。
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
      const int e0= start[v], e1= start[v + 1];
      // 辺が少ない頂点からの緩和のときだけ、行き先の頭を先読みする。多いと、先読みの命令と
      // start[u] の読み込みのほうが重くなる。
      const bool few= e1 - e0 <= 8;
      for(int k= e0; k < e1; ++k) {
        const int u= to[k];
        const unsigned long long nd= dv + wt[k];
        if(nd < d[u]) {
          d[u]= nd, par[u]= v, h.push(nd, u);
          if(few) {
            __builtin_prefetch(&start[u], 0, 3);
            __builtin_prefetch(&start[u + 1], 0, 3);
            if(const int e= start[u]; e < (int)to.size())
              __builtin_prefetch(&to[e], 0, 3), __builtin_prefetch(&wt[e], 0, 3);
          }
        }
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
