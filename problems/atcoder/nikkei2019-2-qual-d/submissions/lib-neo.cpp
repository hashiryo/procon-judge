// https://atcoder.jp/contests/nikkei2019-2-qual/tasks/nikkei2019_2_qual_d
// lib.cpp の RangeToRangeGraph を NeoLibrary のものにした。頂点の数は add_from_range_to_range のたびに
// 増えるので、辺を張り終えてから r2r.n を読む。
#include <algorithm>
#include <iostream>
#include <queue>
#include <utility>
#include <vector>
#include "neo/base/ds/graph/RangeToRangeGraph.hpp"
#include "neo/base/core/graph/adjacency.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, M;
 in >> N >> M;
 RangeToRangeGraph<int> r2r(N);
 for(int i= 0; i < M; ++i) {
  int L, R, C;
  in >> L >> R >> C;
  --L;
  r2r.add_from_range_to_range(L, R, L, R, C);
 }
 const int n= r2r.n;
 auto adj= adjacency_edge(n, r2r.es, Dir::forward);
 static constexpr long long INF= 1ll << 60;
 vector<long long> dist(n, INF);
 priority_queue<pair<long long, int>> pq;
 dist[0]= 0;
 pq.emplace(0, 0);
 while(!pq.empty()) {
  auto [d, v]= pq.top();
  pq.pop();
  if(-d != dist[v]) continue;
  for(int e: adj[v]) {
   int u= r2r.es[e][0] ^ r2r.es[e][1] ^ v;
   int w= r2r.weight[e];
   long long cost= dist[v] + w;
   if(dist[u] > cost) {
    dist[u]= cost;
    pq.emplace(-cost, u);
   }
  }
 }
 out << (dist[N - 1] == INF ? -1 : dist[N - 1]) << '\n';
 return 0;
}
