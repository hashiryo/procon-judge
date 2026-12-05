#pragma once
// 辺を足す順に合併木 (Kruskal の再構成木) を作り、2 頂点の LCA の印 (何本目の辺で合併したか) を答える。
// 全体二分を使わない別の解き方で、O((N + M + Q) log N)。期待出力もこの提出が作る。
#include <algorithm>
#include "pj.hpp"
struct Solver {
 int n, m, q;
 vector<pair<int, int>> edges, qs;
 vector<int> ans;
 explicit Solver(int n, const vector<pair<int, int>>& edges, const vector<pair<int, int>>& qs): n(n), m(edges.size()), q(qs.size()), edges(edges), qs(qs) {}
 void run() {
  vector<int> par(n), sz(n, 1), comp(n), label(2 * n, 0), tpar(2 * n, -1), depth(2 * n, 0);
  for(int i= 0; i < n; ++i) par[i]= comp[i]= i;
  // 根をたどる (経路の圧縮は半分ずつ)。
  auto find= [&](int x) {
   while(par[x] != x) x= par[x]= par[par[x]];
   return x;
  };
  int nodes= n;
  for(int t= 0; t < m; ++t) {
   int u= find(edges[t].first), v= find(edges[t].second);
   if(u == v) continue;
   if(sz[u] < sz[v]) std::swap(u, v);
   // 合併した時刻 t + 1 を印にした節を作り、2 つの部分木をつなぐ。
   const int node= nodes++;
   label[node]= t + 1;
   tpar[comp[u]]= node, tpar[comp[v]]= node;
   par[v]= u, sz[u]+= sz[v], comp[u]= node;
  }
  // 各頂点の、最後の合併木の根。
  vector<int> root_of(n);
  for(int i= 0; i < n; ++i) root_of[i]= comp[find(i)];
  // 親の方が添字が大きいので、大きい方から深さを決められる。
  for(int v= nodes - 1; v >= 0; --v)
   if(tpar[v] != -1) depth[v]= depth[tpar[v]] + 1;
  int lg= 1;
  while((1 << lg) < nodes) ++lg;
  vector<vector<int>> up(lg, vector<int>(nodes));
  for(int v= 0; v < nodes; ++v) up[0][v]= tpar[v] == -1 ? v : tpar[v];
  for(int k= 1; k < lg; ++k)
   for(int v= 0; v < nodes; ++v) up[k][v]= up[k - 1][up[k - 1][v]];
  auto lca= [&](int a, int b) {
   if(depth[a] < depth[b]) std::swap(a, b);
   int d= depth[a] - depth[b];
   for(int k= 0; k < lg; ++k)
    if(d >> k & 1) a= up[k][a];
   if(a == b) return a;
   for(int k= lg - 1; k >= 0; --k)
    if(up[k][a] != up[k][b]) a= up[k][a], b= up[k][b];
   return up[0][a];
  };
  ans.resize(q);
  for(int i= 0; i < q; ++i) {
   const int a= qs[i].first, b= qs[i].second;
   ans[i]= root_of[a] != root_of[b] ? -1 : label[lca(a, b)];
  }
 }
 const vector<int>& answer() const { return ans; }
};
