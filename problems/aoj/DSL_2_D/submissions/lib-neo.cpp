#include <iostream>
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
struct RupdQ {
 using T= int;
 using E= int;
 static void mp(T& v, E f) { v= f; }
 static void cp(E& pre, E suf) { pre= suf; }
};
signed main() {
 int n, q;
 in >> n >> q;
 SegmentTree<RupdQ> seg(n, 0x7fffffff);
 while(q--) {
  bool com;
  in >> com;
  if(com) {
   int i;
   in >> i;
   out << seg[i] << '\n';
  } else {
   int s, t, x;
   in >> s >> t >> x;
   seg.apply(s, t + 1, x);
  }
 }
 return 0;
}
