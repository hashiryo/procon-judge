// lib.cpp の CliqueProblem を NeoLibrary の enumerate_cliques にした。アルゴリズムは変えない。
#include <algorithm>
#include <array>
#include <iostream>
#include <vector>
#include "neo/algo/optimize/clique/clique.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n, m;
 in >> n >> m;
 vector<array<int, 2>> es;
 es.reserve(m);
 vector adj(n, vector(n, 0));
 for(int i= 0; i < m; ++i) {
  int u, v, f;
  in >> u >> v;
  --u, --v;
  in >> f;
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
 out << ans << '\n';
 return 0;
}
