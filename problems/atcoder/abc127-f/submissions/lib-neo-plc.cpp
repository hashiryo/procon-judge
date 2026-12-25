#include <iostream>
#include "neo/algo/optimize/slope/PiecewiseLinearConvex.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int Q;
 in >> Q;
 PiecewiseLinearConvex<int> f;
 while(Q--) {
  int op;
  in >> op;
  if(op == 1) {
   int a, b;
   in >> a >> b;
   f.add_abs(1, a);
   f.add_const(b);
  } else {
   auto [l, r]= f.argmin();
   out << l << " " << f.min().value() << '\n';
  }
 }
 return 0;
}
