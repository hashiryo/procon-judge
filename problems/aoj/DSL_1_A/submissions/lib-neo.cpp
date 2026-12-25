#include <iostream>
#include "neo/base/ds/set/UnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n, q;
 in >> n >> q;
 UnionFind uf(n);
 for(int i= 0; i < q; i++) {
  int c, x, y;
  in >> c >> x >> y;
  if(c) out << uf.same(x, y) << "\n";
  else uf.unite(x, y);
 }
 return 0;
}
