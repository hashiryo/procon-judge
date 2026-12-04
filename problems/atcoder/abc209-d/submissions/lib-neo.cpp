// 偶奇
#include <iostream>
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 int N, Q;
 cin >> N >> Q;
 PotentializedUnionFind<bool> uf(N);
 for(int i= N - 1; i--;) {
  int a, b;
  cin >> a >> b;
  uf.unite(--a, --b, 1);
 }
 while(Q--) {
  int c, d;
  cin >> c >> d;
  cout << (*uf.diff(--c, --d) ? "Road" : "Town") << '\n';
 }
 return 0;
}
