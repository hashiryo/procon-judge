// lib.cpp の Rerooting を NeoLibrary の Rerooting (木は辺の列で渡す) に替えたもの。葉から優先度付きキューで剥がす部分は今の
// Library の Graph の隣接のまま。
#include <array>
#include <iostream>
#include <queue>
#include <vector>
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/core/graph/adjacency.hpp"
#include "neo/base/engine/tree/Rerooting.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 EdgeList g(N, N - 1);
 vector<int> C(N - 1), D(N - 1);
 for(int i= 0; i < N - 1; ++i) in >> g.es[i].u >> g.es[i].v >> C[i] >> D[i], --g.es[i].u, --g.es[i].v;
 auto adje= adjacency_edge(N, g.es, Dir::both);
 vector<int> deg(N);
 for(int v= N; v--;) deg[v]= adje[v].size();
 priority_queue<pair<long long, int>> pq;
 for(int v= N; v--;)
  if(deg[v] == 1) {
   deg[v]= 0;
   int e= adje[v][0];
   long long x= g.es[e].u == v ? D[e] : C[e];
   pq.emplace(-x, g.es[e].to(v));
  }
 vector<long long> ans(N + 1);
 while(pq.size() > 2) {
  auto [c, v]= pq.top();
  pq.pop(), c= -c;
  if(--deg[v] == 1) {
   deg[v]= 0;
   for(int e: adje[v]) {
    int u= g.es[e].to(v);
    if(deg[u] == 0) continue;
    long long x= g.es[e].u == v ? D[e] : C[e];
    pq.emplace(-c - x, u);
    break;
   }
  } else ans[pq.size()]= ans[pq.size() + 1] + c;
 }
 vector<array<int, 2>> es(N - 1);
 for(int i= 0; i < N - 1; ++i) es[i]= {g.es[i].u, g.es[i].v};
 auto put_edge= [&](int v, int e, long long x) { return x + (es[e][0] == v ? C[e] : D[e]); };
 auto op= [](long long l, long long r) { return l + r; };
 auto put_vertex= [](int, long long x) { return x; };
 ans[1]= 1ll << 61;
 for(auto x: Rerooting<long long>(N, es, put_edge, op, 0ll, put_vertex)) ans[1]= min(ans[1], x);
 int Q;
 in >> Q;
 while(Q--) {
  int E;
  in >> E;
  out << ans[E] << '\n';
 }
 return 0;
}
