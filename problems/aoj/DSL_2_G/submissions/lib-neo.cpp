#include <iostream>
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/ds/range/segtree/AddSum.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, Q;
 in >> N >> Q;
 SegmentTree<monoid::AddSum<long long>> seg(N);
 while(Q--) {
  int op, s, t;
  in >> op >> s >> t;
  --s;
  if(op) out << seg.prod(s, t) << '\n';
  else {
   long long x;
   in >> x;
   seg.apply(s, t, x);
  }
 }
 return 0;
}
