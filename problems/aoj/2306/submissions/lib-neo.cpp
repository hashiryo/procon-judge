// lib.cpp の CliqueProblem を NeoLibrary の enumerate_cliques にした。アルゴリズムは変えない。
#include <algorithm>
#include <array>
#include <iostream>
#include <vector>
#include "neo/algo/optimize/clique/clique.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int n, m;
 cin >> n >> m;
 vector<array<int, 2>> es;
 es.reserve(m);
 vector adj(n, vector(n, 0));
 for(int i= 0; i < m; ++i) {
  int u, v, f;
  cin >> u >> v;
  --u, --v;
  cin >> f;
  adj[v][u]= adj[u][v]= f, es.push_back({u, v});
 }
 constexpr int INF= 1'000'010;
 long long ans= 0;
 enumerate_cliques(n, es, [&](const auto& clique) {
  if(clique.size() == 1) return;
  long long a= 0;
  for(int u: clique) {
   int b= INF;
   for(int v: clique)
    if(u != v) b= min(b, adj[u][v]);
   a+= b;
  }
  ans= max(ans, a);
 });
 cout << ans << '\n';
 return 0;
}
