// ポテンシャルUF
#include <iostream>
#include <vector>
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, M, Q;
 cin >> N >> M >> Q;
 PotentializedUnionFind<long long> uf(N);
 vector<bool> isinf(N, false);
 for(int i= 0; i < M; i++) {
  int A, B;
  cin >> A >> B, A--, B--;
  long long C;
  cin >> C;
  if(uf.unite(A, B, C) == 2) isinf[A]= true, isinf[B]= true;
 }
 for(int i= 0; i < N; i++)
  if(isinf[i]) isinf[uf.find(i)]= true;
 while(Q--) {
  int X, Y;
  cin >> X >> Y, X--, Y--;
  if(!uf.same(X, Y)) cout << "nan" << '\n';
  else if(isinf[uf.find(X)]) cout << "inf" << '\n';
  else cout << *uf.diff(X, Y) << '\n';
 }
 return 0;
}
