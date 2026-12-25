#include <iostream>
#include "neo/base/core/geo/Line.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int q;
 in >> q;
 while(q--) {
  Point<int> lp, lq, mp, mq;
  in >> lp >> lq >> mp >> mq;
  auto l= line_through(lp, lq), m= line_through(mp, mq);
  if(is_parallel(l, m)) out << 2 << '\n';
  else if(is_orthogonal(l, m)) out << 1 << '\n';
  else out << 0 << '\n';
 }
 return 0;
}
