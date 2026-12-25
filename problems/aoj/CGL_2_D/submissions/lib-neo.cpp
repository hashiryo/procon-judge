#include <iomanip>
#include <iostream>
#include "neo/base/core/geo/Segment.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 out.fixed(12);
 int q;
 in >> q;
 while(q--) {
  Segment<long double> s, t;
  in >> s.p >> s.q >> t.p >> t.q;
  out << dist(s, t) << '\n';
 }
 return 0;
}
