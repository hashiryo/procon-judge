// 偶奇
#include <iostream>
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, Q;
 in >> N >> Q;
 PotentializedUnionFind<bool> uf(N);
 for(int i= N - 1; i--;) {
  int a, b;
  in >> a >> b;
  uf.unite(--a, --b, 1);
 }
 while(Q--) {
  int c, d;
  in >> c >> d;
  out << (*uf.diff(--c, --d) ? "Road" : "Town") << '\n';
 }
 return 0;
}
