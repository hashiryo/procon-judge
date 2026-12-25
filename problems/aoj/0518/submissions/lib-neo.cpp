#include <algorithm>
#include <iostream>
#include <set>
#include <vector>
#include "neo/base/core/geo/Point.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 for(int n; in >> n && n;) {
  vector<Point<int>> ps(n);
  for(int i= 0; i < n; ++i) in >> ps[i];
  set S(ps.begin(), ps.end());
  int ans= 0;
  for(int i= n; i--;)
   for(int j= i; j--;) {
    auto p1= ps[i], p2= ps[j], v= !(p2 - p1);
    if(S.count(p1 + v) && S.count(p2 + v)) ans= max<int>(ans, dist2(p1, p2));
    if(S.count(p1 - v) && S.count(p2 - v)) ans= max<int>(ans, dist2(p1, p2));
   }
  out << ans << '\n';
 }
 return 0;
}
