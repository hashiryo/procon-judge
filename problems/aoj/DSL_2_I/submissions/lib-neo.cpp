// 遅延伝搬のverify
#include <iostream>
#include "neo/base/ds/range/DynamicSegmentTree.hpp"
#include "neo/base/ds/range/segtree/assign.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n, q;
 in >> n >> q;
 DynamicSegmentTree<monoid::AssignSum<int>> seg(n);
 for(int i= 0; i < q; i++) {
  int op, s, t;
  in >> op >> s >> t;
  if(op == 0) {
   int x;
   in >> x;
   seg.apply(s, t + 1, x);
  } else {
   out << seg.prod(s, t + 1) << '\n';
  }
 }
 return 0;
}
