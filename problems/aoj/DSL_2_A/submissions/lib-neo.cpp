#include <iostream>
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/ds/range/segtree/Min.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n, q;
 in >> n >> q;
 SegmentTree<monoid::Min<int>> seg(n);
 while(q--) {
  int com, x, y;
  in >> com >> x >> y;
  if(com) {
   out << seg.prod(x, y + 1) << '\n';
  } else {
   seg.set(x, y);
  }
 }
 return 0;
}
