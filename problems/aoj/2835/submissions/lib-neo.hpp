#pragma once
// NeoLibrary の MaxFlow (neo/algo/optimize/flow/MaxFlow.hpp) で書いたもの。辺は両向き。容量 1 の辺を 1 本消して流量が減るのは、
// その辺がどれかの最小カットに入るときなので、流し直さずに cut_kinds で見る。
#include "neo/algo/optimize/flow/MaxFlow.hpp"
struct Solver {
 int n;
 const vector<array<i64, 3>>& edges;
 i64 ans= 0;
 Solver(int n, const vector<array<i64, 3>>& edges): n(n), edges(edges) {}
 void run() {
  MaxFlow<i64> g(n);
  for(auto& e: edges) g.add_edge((int)e[0], (int)e[1], e[2], e[2]);
  ans= g.flow(0, n - 1);
  const vector<int> kind= g.cut_kinds(0, n - 1);
  for(size_t i= 0; i < edges.size(); ++i)
   if(edges[i][2] == 1 && kind[i]) {
    --ans;
    break;
   }
  if(ans > 10000) ans= -1;
 }
 i64 answer() const { return ans; }
};
