#include <iomanip>
#include <iostream>
#include "neo/base/core/geo/Line.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 out.fixed(12);
 using P= Point<long double>;
 P p1, p2;
 in >> p1 >> p2;
 Line<long double> l= line_through(p1, p2);
 int q;
 in >> q;
 while(q--) {
  P p;
  in >> p;
  auto ans= l.project(p);
  out << ans.x << " " << ans.y << '\n';
 }
 return 0;
}
