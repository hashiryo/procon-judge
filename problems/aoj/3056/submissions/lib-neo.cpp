#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/Point.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using R= long double;
 const R sq3= sqrt(3.0);
 int N;
 in >> N;
 vector<Point<R>> ps(N);
 for(int i= 0; i < N; i++) in >> ps[i];
 R ans= 1e12;
 for(int i= N; i--;) {
  auto p= ps[i], q= ps[(i + 1) % N], v= q - p;
  R mx= 0, mn= 0;
  for(const auto& r: ps) {
   auto w= r - p;
   R y= cross(v, w), x= dot(v, w), yy= y / sq3;
   mx= max(mx, x + yy), mn= min(mn, x - yy);
  }
  ans= min(ans, (mx - mn) / sqrt((long double)norm2(v)));
 }
 out.fixed(12), out <<ans << '\n';
 return 0;
}
