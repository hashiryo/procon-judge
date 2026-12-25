#include <iostream>
#include <vector>
#include <queue>
#include <cmath>
#include "neo/base/core/util/fibonacci_search.hpp"
#include "neo/base/core/algebra/Rational.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, M;
 in >> N >> M;
 vector<int> A(M), B(M);
 vector<long long> C(M), D(M);
 vector<vector<int>> adj(N);
 for(int i= 0; i < M; ++i) {
  in >> A[i] >> B[i] >> C[i] >> D[i], --A[i], --B[i];
  adj[A[i]].push_back(i), adj[B[i]].push_back(i);
 }
 priority_queue<pair<long long, int>> pq;
 static constexpr long long INF= 1e18;
 long long dist[N];
 fill_n(dist, N, INF);
 dist[0]= 0, pq.emplace(0, 0);
 while(!pq.empty()) {
  auto [d, u]= pq.top();
  pq.pop();
  d= -d;
  if(dist[u] != d) continue;
  for(auto e: adj[u]) {
   int v= A[e] ^ B[e] ^ u;
   auto f= [&](long long t) { return Rational<__int128, false>((__int128)(t + C[e]) * (t + 1) + D[e], t + 1); };
   auto [_, nd_f]= fibonacci_search<false>(f, d, max(d, D[e]));
   long long nd= floor(nd_f);
   if(dist[v] > nd) dist[v]= nd, pq.emplace(-nd, v);
  }
 }
 out << (dist[N - 1] == INF ? -1 : dist[N - 1]) << '\n';
 return 0;
}
