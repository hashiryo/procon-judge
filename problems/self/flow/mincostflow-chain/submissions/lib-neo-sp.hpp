#pragma once
// NeoLibrary の SeriesParallelMinCostFlow で解く。直並列でない族 (buysell、deadline など) と、分配の見積もりが
// 重い網は、SeriesParallelMinCostFlow の中でネットワーク単体法に切り替わる。ここでは、直並列の縮約が
// 失敗したとき (nullopt: 木幅 3 以上か、流れが無い) に、ネットワーク単体法 (MinCostFlow の第 3 引数を true) で解く。
#include "neo/algo/optimize/flow/MinCostFlow.hpp"
#include "neo/algo/optimize/flow/SeriesParallelMinCostFlow.hpp"
struct Solver {
 int n, m;
 vector<i64> b;
 vector<array<i64, 5>> edges;
 bool ok= false;
 __int128 total= 0;
 vector<i64> pot, fl;
 Solver(int n, const vector<i64>& b, const vector<array<i64, 5>>& edges): n(n), m((int)edges.size()), b(b), edges(edges) {}
 void run() {
  vector<SeriesParallelMinCostFlow<long long>::Edge> es(m);
  for(int i= 0; i < m; ++i) es[i]= {(int)edges[i][0], (int)edges[i][1], edges[i][2], edges[i][3], edges[i][4]};
  SeriesParallelMinCostFlow<long long> sps(n, b, es);
  if(auto v= sps.solve()) {
   ok= true, total= (__int128)*v;
   fl.resize(m), pot.resize(n);
   for(int i= 0; i < m; ++i) fl[i]= sps.flow(i);
   for(int v= 0; v < n; ++v) pot[v]= sps.potential(v);
   return;
  }
  MinCostFlow<long long, long long, true> g(n);
  for(int v= 0; v < n; ++v) g.add_supply(v, b[v]);
  for(auto& e: edges) g.add_edge((int)e[0], (int)e[1], e[2], e[3], e[4]);
  if(!(ok= g.solve())) return;
  total= g.cost();
  auto p= g.potential();
  pot.assign(p.begin(), p.end()), fl.resize(m);
  for(int i= 0; i < m; ++i) fl[i]= g.get_edge(i).flow;
 }
 bool feasible() const { return ok; }
 __int128 cost() const { return total; }
 const vector<i64>& potential() const { return pot; }
 const vector<i64>& flow() const { return fl; }
};
