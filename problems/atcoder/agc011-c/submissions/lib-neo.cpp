// ポテンシャルUF (2部グラフ判定+連結成分)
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
 vector<int> b(N, 1);
 for(int i= 0; i < M; ++i) {
  int u, v;
  in >> u >> v, --u, --v;
  int x= uf.find(u), y= uf.find(v);
  b[x]= b[y]= b[x] & b[y];
  if(uf.unite(u, v, 1) == 2) b[x]= b[y]= 0;
 }
 long long one= 0, bin= 0, oth= 0;
 vector<int> used(N, 0);
 for(int i= 0; i < N; ++i) {
  int v= uf.find(i);
  if(used[v]) continue;
  used[v]= 1;
  if(uf.size(v) == 1) ++one;
  else if(b[v]) ++bin;
  else ++oth;
 }
 out << one * N * 2 - one * one + bin * bin * 2 + bin * oth * 2 + oth * oth << '\n';
 return 0;
}
