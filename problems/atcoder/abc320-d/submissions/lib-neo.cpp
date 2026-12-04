// ポテンシャルUF
#include <iostream>
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 int N, M;
 cin >> N >> M;
 PotentializedUnionFind<long long> ufx(N), ufy(N);
 for(int i= 0; i < M; ++i) {
  int A, B, X, Y;
  cin >> A >> B >> X >> Y, --A, --B;
  ufx.unite(B, A, X), ufy.unite(B, A, Y);
 }
 for(int i= 0; i < N; ++i) {
  if(ufx.same(0, i)) cout << *ufx.diff(i, 0) << " " << *ufy.diff(i, 0) << '\n';
  else cout << "undecidable" << '\n';
 }
 return 0;
}
