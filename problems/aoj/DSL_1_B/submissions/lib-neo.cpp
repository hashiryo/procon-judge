// ポテンシャルUF
#include <iostream>
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n, q;
 in >> n >> q;
 PotentializedUnionFind<int> uf(n);
 for(int i= 0; i < q; i++) {
  int c, x, y;
  in >> c >> x >> y;
  if(c) {
   if(uf.same(x, y)) out << *uf.diff(x, y) << "\n";
   else out << "?\n";
  } else {
   int z;
   in >> z;
   uf.unite(x, y, z);
  }
 }
 return 0;
}
