// https://oj.uz/problem/view/APIO16_fireworks
#include <sstream>
#include <iostream>
#include <string>
#include <cassert>
#include "mylib/optimization/PiecewiseLinearConvex.hpp"
#include "mylib/graph/Graph.hpp"
using namespace std;
bool test(int (*solve)(stringstream&, stringstream&), string in, string expected) {
 stringstream scin(in), scout;
 solve(scin, scout);
 return scout.str() == expected;
}
namespace TEST {
signed main(stringstream& scin, stringstream& scout) {
 using PLC= PiecewiseLinearConvex<long long>;
 int N, M;
 scin >> N >> M;
 Graph g(N + M, N + M - 1);
 vector<int> C(N + M - 1);
 for(int i= 0, p; i < N + M - 1; ++i) scin >> p >> C[i], g[i]= {p - 1, i + 1};
 auto adj= g.adjacency_edge(1);
 auto dfs= [&](auto&& dfs, int v) -> PLC {
  PLC f;
  if(adj[v].size() == 0) {
   f.add_inf(), f.add_inf(true);
   return f;
  }
  for(int e: adj[v]) {
   int u= g[e].to(v);
   PLC fu= dfs(dfs, u);
   fu.shift(C[e]);
   fu.add_linear(1);
   fu.chmin_slide_win(-C[e], 0);
   fu.add_linear(-2);
   fu.chmin_cum();
   fu.add_linear(1);
   f+= fu;
  }
  return f;
 };
 scout << (long long)dfs(dfs, 0).min().value() << '\n';
 return 0;
}
}
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 stringstream scin, scout;
 scin << cin.rdbuf();
 TEST::main(scin, scout);
 cout << scout.str();
 return 0;
}
