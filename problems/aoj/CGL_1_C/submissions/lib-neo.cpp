#include <iostream>
#include "neo/base/core/geo/Point.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using P= Point<int>;
 P p0, p1;
 in >> p0 >> p1;
 int q;
 in >> q;
 while(q--) {
  P p2;
  in >> p2;
  out << ccw_name(ccw(p0, p1, p2)) << '\n';
 }
 return 0;
}
