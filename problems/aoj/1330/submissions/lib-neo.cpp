// ポテンシャルUF
#include <iostream>
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 for(int N, M; cin >> N >> M && N;) {
  PotentializedUnionFind<int> uf(N);
  for(int i= 0; i < M; ++i) {
   char op;
   int a, b;
   cin >> op >> a >> b, --a, --b;
   if(op == '!') {
    int w;
    cin >> w;
    uf.unite(b, a, w);
   } else {
    if(uf.same(a, b)) cout << *uf.diff(b, a) << '\n';
    else cout << "UNKNOWN\n";
   }
  }
 }
 return 0;
}
