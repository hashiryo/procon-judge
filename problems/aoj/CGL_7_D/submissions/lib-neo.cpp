#include <iomanip>
#include <iostream>
#include "neo/base/core/geo/Circle.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 out.fixed(12);
 using R= long double;
 Circle<R> c;
 in >> c.o >> c.r;
 int q;
 in >> q;
 while(q--) {
  Point<R> lp, lq;
  in >> lp >> lq;
  auto ps= cross_points(c, line_through(lp, lq));
  Point<R> p1= ps[0];
  Point<R> p2= ps.size() > 1 ? ps[1] : ps[0];
  if(p2 < p1) swap(p1, p2);
  out << p1.x << " " << p1.y << " " << p2.x << " " << p2.y << '\n';
 }
 return 0;
}
