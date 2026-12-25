#include <algorithm>
#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/SegmentArrangement.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 out.fixed(6);
 using R= long double;
 using P= Point<R>;
 for(int n; in >> n && n;) {
  vector<R> a(n + 2), b(n + 2), c(n + 2), d(n + 2);
  for(int i= 1; i <= n; ++i) in >> a[i];
  for(int i= 1; i <= n; ++i) in >> b[i];
  for(int i= 1; i <= n; ++i) in >> c[i];
  for(int i= 1; i <= n; ++i) in >> d[i];
  a[0]= b[0]= c[0]= d[0]= 0, a[n + 1]= b[n + 1]= c[n + 1]= d[n + 1]= 1;
  vector<Segment<R>> ss;
  for(int i= 0; i < n + 2; ++i) ss.emplace_back(P(a[i], 0), P(b[i], 1)), ss.emplace_back(P(0, c[i]), P(1, d[i]));
  SegmentArrangement<R> sa(ss);
  R ans= 0;
  for(int f= sa.face_size(); f--;) ans= max(ans, (R)sa.area(f));
  out << ans << '\n';
 }
 return 0;
}
