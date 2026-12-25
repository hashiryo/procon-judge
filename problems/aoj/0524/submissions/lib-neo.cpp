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
 for(int m; in >> m && m;) {
  vector<Point<int>> ps(m);
  for(int i= 0; i < m; ++i) in >> ps[i];
  int n;
  in >> n;
  vector<Point<int>> qs(n);
  for(int i= 0; i < n; ++i) in >> qs[i];
  set S(qs.begin(), qs.end());
  Point<int> ans;
  for(int i= n; i--;) {
   auto v= qs[i] - ps[0];
   bool isok= true;
   for(int j= m; --j;) isok&= S.count(ps[j] + v);
   if(isok) ans= v;
  }
  out << ans.x << " " << ans.y << '\n';
 }
 return 0;
}
