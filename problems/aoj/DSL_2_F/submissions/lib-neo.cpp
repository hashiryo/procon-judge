#include <iostream>
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/ds/range/segtree/assign.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n, q;
 in >> n >> q;
 SegmentTree<monoid::AssignMin<int>> seg(n);
 while(q--) {
  int com, s, t;
  in >> com >> s >> t;
  if(com) {
   out << seg.prod(s, t + 1) << '\n';
  } else {
   int x;
   in >> x;
   seg.apply(s, t + 1, x);
  }
 }
 return 0;
}
