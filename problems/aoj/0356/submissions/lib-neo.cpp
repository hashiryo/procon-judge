#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/Circle.hpp"
#include "neo/base/core/geo/Polygon.hpp"
#include "neo/base/core/geo/intersection_area.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Real= long double;
 out.fixed(10);
 int N, R;
 in >> N >> R;
 vector<Polygon<Real>> gs(N);
 for(int i= 0; i < N; ++i) {
  Real x, w, h;
  in >> x >> w >> h;
  gs[i]= Polygon<Real>({{x, 0}, {x + w, 0}, {x + w, h}, {x, h}});
 }
 gs.emplace_back(Polygon<Real>({{-200, 0}, {200, 0}, {200, -200}, {-200, -200}}));
 Real all= M_PI * R * R;
 Real low= 0, high= 200;
 for(int cnt= 100; cnt--;) {
  Real y= (low + high) / 2;
  Real area= 0;
  Circle<Real> c(Point<Real>(0, y), R);
  for(const auto& g: gs) area+= intersection_area(g, c);
  if(area * 2 < all) high= y;
  else low= y;
 }
 out << low << '\n';
 return 0;
}
