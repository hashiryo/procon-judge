// https://www.codechef.com/problems/TREEBAL
// NeoLibrary の PiecewiseLinearConvex (neo/algo/optimize/slope/)、EdgeList と adjacency_edge
// (neo/base/ds/graph/) で、木の上の区分線形凸の DP を回す。今の Library の lib.cpp と同じ算法。
// Neo の PLC は永続でないので、子の関数は写さずに親へ移す。辺の値を戻すときに要るのは、子の関数の傾きが
// -D と D になる点 (lo と hi) だけなので、移す前に控え、戻すときは x - C を [lo, hi] に丸める。
// 丸めた点は f_u(x') + D|x' - (x - C)| を最小にする。子の関数を丸ごと写すと、記憶量が N と深さの積になる。
#include <algorithm>
#include <limits>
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
  vector<long long> lo(N), hi(N);
  auto dfs= [&](auto&& dfs, int v, int p) -> void {
   if(adj[v].size() == (p != -1)) {
    fs[v].add_inf(), fs[v].add_inf(true);
    return;
   }
   for(int e: adj[v]) {
    int u= g.es[e].to(v);
    if(u == p) continue;
    dfs(dfs, u, v);
    PLC& f= fs[u];
    f.add_linear(D[e]);
    // argmin は最小を取る区間が定義域の端の無い側へ伸びるとき {1, 0} を返す。そのときは丸めが効かない。
    if(auto [a, b]= f.argmin(); a <= b) lo[u]= a;
    else lo[u]= numeric_limits<long long>::min();
    f.add_linear(-2 * D[e]);
    if(auto [a, b]= f.argmin(); a <= b) hi[u]= b;
    else hi[u]= numeric_limits<long long>::max();
    f.add_linear(D[e]);
    f.shift(C[e]);
    f.add_linear(-D[e]);
    f.chmin_cum();
    f.add_linear(D[e] * 2);
    f.chmin_cum(true);
    f.add_linear(-D[e]);
    fs[v]+= std::move(f);
   }
  };
  dfs(dfs, 0, -1);
  scout << (long long)fs[0].min().value() << '\n';
  vector<long long> ans(N - 1);
  auto dfs2= [&](auto&& dfs2, int v, int p, long long x) -> void {
   for(int e: adj[v]) {
    int u= g.es[e].to(v);
    if(u == p) continue;
    const long long y= clamp(x - C[e], lo[u], hi[u]);
    ans[e]= x - y;
    dfs2(dfs2, u, v, y);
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
