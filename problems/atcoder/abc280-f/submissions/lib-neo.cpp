// ポテンシャルUF
#include <iostream>
#include <vector>
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, M, Q;
 in >> N >> M >> Q;
 PotentializedUnionFind<long long> uf(N);
 vector<bool> isinf(N, false);
 for(int i= 0; i < M; i++) {
  int A, B;
  in >> A >> B, A--, B--;
  long long C;
  in >> C;
  if(uf.unite(A, B, C) == 2) isinf[A]= true, isinf[B]= true;
 }
 for(int i= 0; i < N; i++)
  if(isinf[i]) isinf[uf.find(i)]= true;
 while(Q--) {
  int X, Y;
  in >> X >> Y, X--, Y--;
  if(!uf.same(X, Y)) out << "nan" << '\n';
  else if(isinf[uf.find(X)]) out << "inf" << '\n';
  else out << *uf.diff(X, Y) << '\n';
 }
 return 0;
}
