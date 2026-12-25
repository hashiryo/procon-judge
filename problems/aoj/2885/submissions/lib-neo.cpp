// 2色 + 連結成分
#include <bitset>
#include <iostream>
#include <vector>
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 for(int N, M; in >> N >> M && N;) {
  PotentializedUnionFind<bool> uf(N);
  bool isok= true;
  for(int i= 0; i < M; ++i) {
   int u, v;
   in >> u >> v;
   isok&= uf.unite(--u, --v, 1) != 2;
  }
  if(!isok) {
   out << 0 << '\n';
   continue;
  }
  vector<int> cnt(N);
  for(int i= 0; i < N; ++i) cnt[uf.find(i)]+= uf.potential(i);
  bitset<1010> dp;
  dp[0]= 1;
  for(int i= 0; i < N; ++i) {
   if(i != uf.find(i)) continue;
   dp= (dp << cnt[i]) | (dp << (uf.size(i) - cnt[i]));
  }
  vector<int> ans;
  for(int i= 0; i <= N; i+= 2)
   if(dp[i]) ans.push_back(i / 2);
  out << ans.size() << '\n';
  for(int a: ans) out << a << '\n';
 }
 return 0;
}
