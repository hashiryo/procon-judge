#include <algorithm>
#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/Circle.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 out.fixed(12);
 using R= long double;
 Circle<R> c, d;
 in >> c.o >> c.r >> d.o >> d.r;
 vector<Point<R>> ps;
 for(auto& l: common_tangent(c, d)) ps.push_back(cross_points(c, l)[0]);
 // x が数学的に等しい 2 点は、計算の誤差で x の比較が逆になる。x は EPS で比べ、y で決める。
 sort(ps.begin(), ps.end(), [](const Point<R>& a, const Point<R>& b) {
  if(int s= sgn(a.x - b.x); s) return s < 0;
  return a.y < b.y;
 });
 for(auto& p: ps) out << p.x << " " << p.y << '\n';
 return 0;
}
