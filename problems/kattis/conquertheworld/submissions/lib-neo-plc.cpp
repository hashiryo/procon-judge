// https://icpc.kattis.com/problems/conquertheworld
#include <sstream>
#include <iostream>
#include <string>
#include <cassert>
#include "neo/algo/optimize/slope/PiecewiseLinearConvex.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/core/graph/adjacency.hpp"
using namespace std;
bool test(int (*solve)(stringstream&, stringstream&), string in, string expected) {
 stringstream scin(in), scout;
 solve(scin, scout);
 return scout.str() == expected;
}
namespace TEST {
signed main(stringstream& scin, stringstream& scout) {
 int n;
 scin >> n;
 EdgeList g(n, n - 1);
 vector<int> c(n - 1);
 for(int i= 0; i < n - 1; ++i) scin >> g.es[i].u >> g.es[i].v >> c[i], --g.es[i].u, --g.es[i].v;
 vector<int> x(n), y(n);
 for(int i= 0; i < n; ++i) scin >> x[i] >> y[i];
 using PLC= PiecewiseLinearConvex<long long>;
 auto adj= adjacency_edge(n, g.es, Dir::both);
 auto dfs= [&](auto&& dfs, int v, int p) -> PLC {
  PLC f;
  f.add_inf(true);
  for(int e: adj[v]) {
   int u= g.es[e].to(v);
   if(u == p) continue;
   PLC f_= dfs(dfs, u, v);
   f_.chmin_slide_win(-c[e], c[e]);
   f+= std::move(f_);
  }
  f.add_linear(y[v] - x[v]);
  return f;
 };
 scout << (long long)-dfs(dfs, 0, -1).min().value() << '\n';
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
