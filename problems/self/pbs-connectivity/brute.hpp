#pragma once
// 愚直解。問いごとに、辺を先頭から足し直して連結になる時刻を探す O(QM α)。突き合わせ専用で、提出ではない。
#include "pj.hpp"
struct Solver {
 int n, m, q;
 vector<pair<int, int>> edges, qs;
 vector<int> ans, p;
 explicit Solver(int n, const vector<pair<int, int>>& edges, const vector<pair<int, int>>& qs): n(n), m(edges.size()), q(qs.size()), edges(edges), qs(qs) {}
 int find(int x) {
  while(p[x] != x) x= p[x]= p[p[x]];
  return x;
 }
 void run() {
  p.resize(n);
  ans.assign(q, -1);
  for(int i= 0; i < q; ++i) {
   for(int v= 0; v < n; ++v) p[v]= v;
   const int a= qs[i].first, b= qs[i].second;
   if(find(a) == find(b)) {
    ans[i]= 0;
    continue;
   }
   for(int t= 0; t < m; ++t) {
    int u= find(edges[t].first), v= find(edges[t].second);
    if(u != v) p[v]= u;
    if(find(a) == find(b)) {
     ans[i]= t + 1;
     break;
    }
   }
  }
 }
 const vector<int>& answer() const { return ans; }
};
