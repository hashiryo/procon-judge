#include <iostream>
#include <vector>
#include "neo/base/core/geo/Convex.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using R= long double;
 R mx= 10000;
 Convex<R> all({{0, 0}, {mx, 0}, {mx, mx}, {0, mx}});
 for(int n; in >> n && n;) {
  vector<Point<R>> ps(n);
  for(auto& p: ps) in >> p;
  auto cv= all;
  for(int i= 0; i < n; ++i) cv= cv.cut(line_through(ps[i], ps[(i + 1) % n]));
  out << (cv.size() > 0) << '\n';
 }
 return 0;
}
