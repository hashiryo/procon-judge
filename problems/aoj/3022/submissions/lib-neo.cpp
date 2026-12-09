// lib.cpp の Graph と block_cut_tree を NeoLibrary のものにした。辺は構造化束縛で 2 つの端点に分けられる列で読み、
// block-cut 木の辺の列 (EdgeRange) をそのまま adjacency_vertex に渡す。
#include <algorithm>
#include <array>
#include <iostream>
#include <vector>
#include "neo/base/core/graph/adjacency.hpp"
#include "neo/algo/decide/graph/block_cut_tree.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, M;
 cin >> N >> M;
 vector<long long> w(N);
 for(int i= 0; i < N; ++i) cin >> w[i];
 vector<array<int, 2>> es(M);
 for(int i= 0; i < M; ++i) cin >> es[i][0] >> es[i][1], --es[i][0], --es[i][1];
 auto bct= block_cut_tree(N, es);
 int K= bct.n;
 auto adj= adjacency_vertex(K, bct.es, Dir::both);
 w.resize(K);
 vector<int> par(K);
 auto dfs= [&](auto&& dfs, int v, int p) -> void {
  par[v]= p;
  for(int u: adj[v])
   if(u != p) dfs(dfs, u, v), w[v]+= w[u];
 };
 dfs(dfs, 0, -1);
 for(int v= 0; v < N; ++v) {
  long long ans= w[0] - w[v];
  for(int u: adj[v])
   if(u != par[v]) ans= max(ans, w[u]);
  cout << ans << '\n';
 }
 return 0;
}
