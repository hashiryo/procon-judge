// lib.cpp の RangeToRangeGraph を NeoLibrary のものにした。作ったグラフの頂点の数と辺の並びと重みは、
// r2r.n、r2r.es、r2r.weight で受け取り、隣接は adjacency_edge で組む。
#include <iostream>
#include <vector>
#include <algorithm>
#include <deque>
#include "neo/base/core/graph/adjacency.hpp"
#include "neo/base/ds/graph/RangeToRangeGraph.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 RangeToRangeGraph<int> r2r(N);
 for(int i= 1; i < N; ++i) {
  int R;
  in >> R;
  r2r.add_to_range(i - 1, i, R, 1);
 }
 int n= r2r.n;
 auto adj= adjacency_edge(n, r2r.es, Dir::forward);
 deque<int> dq;
 int dist[n], used[n];
 fill_n(dist, n, 1 << 30);
 fill_n(used, n, 0);
 dist[0]= 0;
 dq.push_back(0);
 while(!dq.empty()) {
  int v= dq.front();
  dq.pop_front();
  if(v == N - 1) break;
  if(used[v]) continue;
  used[v]= true;
  for(int e: adj[v]) {
   int u= r2r.es[e][0] ^ r2r.es[e][1] ^ v;
   int c= r2r.weight[e];
   if(dist[u] > dist[v] + c) {
    dist[u]= dist[v] + c;
    if(c) dq.push_back(u);
    else dq.push_front(u);
   }
  }
 }
 out << dist[N - 1] << '\n';
 return 0;
}
