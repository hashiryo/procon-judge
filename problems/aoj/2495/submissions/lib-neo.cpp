#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/intersection_area.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Real= long double;
 int N, R;
 in >> N >> R;
 vector<Point<Real>> ps(N);
 for(auto& p: ps) in >> p;
 Polygon<Real> g(ps);
 Real ans= 0, pre= 0;
 for(int r= 1; r <= R; ++r) {
  Circle<Real> c({0, 0}, r - 1), d({0, 0}, r);
  Real cur= intersection_area(g, d);
  Real b= cur - pre;
  if(r & 1) ans+= b;
  else ans+= d.area() - c.area() - b;
  pre= cur;
 }
 out.fixed(10), out <<ans << '\n';
 return 0;
}
