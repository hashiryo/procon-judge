// ポテンシャルUF (2色塗り分け+連結成分)
#include <algorithm>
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
 PotentializedUnionFind<bool> uf(N);
 bool odd[N];
 fill_n(odd, N, 0);
 for(int i= 0; i < M; ++i) {
  int A, B;
  in >> A >> B, --A, --B;
  int x= uf.find(A), y= uf.find(B);
  odd[x]= odd[y]= odd[x] | odd[y];
  if(uf.unite(A, B, 1) == 2) odd[uf.find(A)]= 1;
 }
 int cnt[N];
 fill_n(cnt, N, 0);
 for(int i= 0; i < N; ++i)
  if(uf.potential(i)) ++cnt[uf.find(i)];
 int Z= N / 3, X= (N + 2) / 3, Y= (N + 1) / 3;
 bool dp[X + 1][Y + 1];
 for(int i= X + 1; i--;)
  for(int j= Y + 1; j--;) dp[i][j]= 0;
 dp[0][0]= 1;
 for(int i= 0; i < N; ++i) {
  if(uf.find(i) != i) continue;
  if(odd[i]) {
   Z-= uf.size(i);
   if(Z < 0) return out << "No" << '\n', 0;
   continue;
  }
  int a= cnt[i], b= uf.size(i) - cnt[i];
  for(int j= X + 1; j--;)
   for(int k= Y + 1; k--;) {
    if(j >= a && k >= b) dp[j][k]|= dp[j - a][k - b];
    if(j >= b && k >= a) dp[j][k]|= dp[j - b][k - a];
   }
 }
 out << (dp[X][Y] ? "Yes" : "No") << '\n';
 return 0;
}
