// https://www.codechef.com/problems/TREEBAL
// NeoLibrary の PiecewiseLinearConvex (neo/algo/optimize/slope/)、EdgeList と adjacency_edge
// (neo/base/ds/graph/) で、木の上の区分線形凸の DP を回す。今の Library の lib.cpp と同じ算法。
// Neo の PLC は永続でないので、子の PLC は丸ごとコピーする。プールの管理は Neo の型に無いので呼ばない。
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
 using PLC= PiecewiseLinearConvex<long long>;
 int T;
 scin >> T;
 while(T--) {
  int N;
  scin >> N;
  EdgeList g(N);
  vector<int> C(N - 1), D(N - 1);
  for(int i= 0; i < N - 1; ++i) {
   int a, b;
   scin >> a >> b >> C[i] >> D[i];
   g.add_edge(a - 1, b - 1);
  }
  auto adj= adjacency_edge(N, g.es, Dir::both);
  vector<PLC> fs(N);
  auto dfs= [&](auto&& dfs, int v, int p) -> void {
   if(adj[v].size() == (p != -1)) {
    fs[v].add_inf(), fs[v].add_inf(true);
    return;
   }
   for(int e: adj[v]) {
    int u= g.es[e].to(v);
    if(u == p) continue;
    dfs(dfs, u, v);
    PLC f= fs[u];
    f.shift(C[e]);
    f.add_linear(-D[e]);
    f.chmin_cum();
    f.add_linear(D[e] * 2);
    f.chmin_cum(true);
    f.add_linear(-D[e]);
    fs[v]+= f;
   }
  };
  dfs(dfs, 0, -1);
  scout << (long long)fs[0].min().value() << '\n';
  vector<long long> ans(N - 1);
  auto dfs2= [&](auto&& dfs2, int v, int p, long long x) -> void {
   for(int e: adj[v]) {
    int u= g.es[e].to(v);
    if(u == p) continue;
    PLC f= fs[u];
    f.add_abs(D[e], x - C[e]);
    auto [l, r]= f.argmin();
    ans[e]= x - l;
    dfs2(dfs2, u, v, l);
   }
  };
  auto [l, r]= fs[0].argmin();
  dfs2(dfs2, 0, -1, l);
  for(int i= 0; i < N - 1; ++i) scout << ans[i] << '\n';
 }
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
