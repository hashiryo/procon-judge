#include <iostream>
#include <vector>
#include <queue>
#include <cmath>
#include "neo/base/core/util/fibonacci_search.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, M, S, G;
 in >> N >> M >> S >> G;
 --S, --G;
 int U[M], V[M];
 long long A[M], B[M];
 vector<int> adj[N];
 for(int i= 0; i < M; ++i) {
  in >> U[i] >> V[i] >> A[i] >> B[i], --U[i], --V[i];
  adj[U[i]].push_back(i), adj[V[i]].push_back(i);
 }
 priority_queue<pair<long long, int>> pq;
 static constexpr long long INF= 1e18;
 long long dist[N];
 fill_n(dist, N, INF);
 dist[S]= 0, pq.emplace(0, S);
 while(!pq.empty()) {
  auto [d, u]= pq.top();
  pq.pop();
  d= -d;
  if(dist[u] != d) continue;
  for(auto e: adj[u]) {
   int v= U[e] ^ V[e] ^ u;
   auto f= [&](long long x) { return x + double(B[e]) / (x + A[e]); };
   auto [_, nd_f]= fibonacci_search<false>(f, d, max(d, B[e]));
   long long nd= ceil(nd_f) + 0.5;
   if(dist[v] > nd) dist[v]= nd, pq.emplace(-nd, v);
  }
 }
 out << (dist[G] == INF ? -1 : dist[G]) << '\n';
 return 0;
}
