#include <iostream>
#include "neo/base/core/geo/Segment.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int q;
 in >> q;
 while(q--) {
  Segment<long double> s, t;
  in >> s.p >> s.q >> t.p >> t.q;
  out << (intersection(s, t) != Intersection::disjoint) << '\n';
 }
 return 0;
}
