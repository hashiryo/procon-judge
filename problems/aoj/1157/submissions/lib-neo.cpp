#include <algorithm>
#include <iomanip>
#include <iostream>
#include "neo/base/core/geo/Polygon.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using R= long double;
 out.fixed(12);
 for(int N; in >> N && N;) {
  Segment<R> s;
  in >> s.p >> s.q;
  R ans= 1e10;
  for(int i= 0; i < N; i++) {
   R l, d, r, u, h;
   in >> l >> d >> r >> u >> h;
   Polygon<R> g({{l, d}, {r, d}, {r, u}, {l, u}});
   R dis= sqrt((long double)dist2(g, s));
   if(dis <= h) ans= min(ans, dis);
   else ans= min(ans, (dis * dis + h * h) / (2 * h));
  }
  out << ans << '\n';
 }
 return 0;
}
