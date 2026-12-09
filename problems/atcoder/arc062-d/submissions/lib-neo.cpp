// https://atcoder.jp/contests/arc062/tasks/arc062_d
// block-cut 木と数珠 (NeoLibrary の block_cut_tree、ZMod、Factorial で書いた写し)
#include <array>
#include <iostream>
#include <numeric>
#include <vector>
#include "neo/algo/decide/graph/block_cut_tree.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/factorial.hpp"
#include "neo/base/core/graph/adjacency.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 using Mint= ZMod<1000000007>;
 Factorial<Mint> F;
 int N, M, K;
 cin >> N >> M >> K;
 vector<array<int, 2>> g(M);
 for(int i= 0; i < M; ++i) cin >> g[i][0] >> g[i][1], --g[i][0], --g[i][1];
 auto bct= block_cut_tree(N, g);
 auto bcta= adjacency_vertex(bct.n, bct.es, Dir::both);
 int n= bct.n;
 vector<vector<int>> es(n - N);
 for(int e= M; e--;) {
  auto [s, d]= g[e];
  int x= -1;
  for(int u: bcta[s])
   for(int v: bcta[d])
    if(u == v) x= u;
  es[x - N].push_back(e);
 }
 Mint ans= 1;
 for(int i= N; i < n; ++i) {
  int m= bcta[i].size();
  if(m == 2) {
   ans*= K;
   continue;
  }
  vector<int> deg(N);
  for(int e: es[i - N]) {
   auto [a, b]= g[e];
   ++deg[a], ++deg[b];
  }
  bool is_cyc= true;
  for(int u: bcta[i]) is_cyc&= (deg[u] == 2);
  if(is_cyc) {
   Mint cnt= 0;
   for(int j= 1; j <= m; ++j) cnt+= Mint(K).pow(gcd(m, j));
   cnt/= m;
   ans*= cnt;
  } else ans*= F.nHr(K, (int)es[i - N].size());
 }
 cout << ans << '\n';
 return 0;
}
