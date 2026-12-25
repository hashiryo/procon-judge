// https://atcoder.jp/contests/arc099/tasks/arc099_c
// 2色塗り分け+連結成分
#include <algorithm>
#include <bitset>
#include <iostream>
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, M;
 in >> N >> M;
 bool adj[N][N];
 for(int i= N; i--;)
  for(int j= i; j--;) adj[i][j]= adj[j][i]= 1;
 for(int i= M; i--;) {
  int A, B;
  in >> A >> B, --A, --B;
  adj[A][B]= adj[B][A]= 0;
 }
 PotentializedUnionFind<bool> uf(N);
 for(int i= N; i--;)
  for(int j= i; j--;)
   if(adj[i][j])
    if(uf.unite(i, j, 1) == 2) return out << "-1\n", 0;
 int cnt[N];
 fill_n(cnt, N, 0);
 for(int i= N; i--;)
  if(uf.potential(i)) ++cnt[uf.find(i)];
 bitset<701> dp;
 dp[0]= 1;
 for(int i= N; i--;) {
  if(uf.find(i) != i) continue;
  dp= (dp << cnt[i]) | (dp << (uf.size(i) - cnt[i]));
 }
 int ans= N * N;
 for(int i= N + 1; i--;)
  if(dp[i]) ans= min(ans, i * (i - 1) / 2 + (N - i) * (N - i - 1) / 2);
 out << ans << '\n';
 return 0;
}
