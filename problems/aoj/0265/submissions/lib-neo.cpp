#include <algorithm>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/Polygon.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner scanner;
Printer printer;
signed main() {
 using R= long double;
 using u128= __uint128_t;
 for(int n; scanner >> n && n;) {
  vector<Point<R>> ps(n);
  for(int i= 0; i < n; ++i) scanner >> ps[i];
  Polygon g(ps);
  auto es= g.edges();
  vector<Segment<R>> ss;
  for(const auto& e: es) {
   vector<Point<R>> ps{e.p, e.q};
   for(const auto& f: es) {
    auto cp= cross_points(e, line_through(f.p, f.q));
    if(cp.size()) ps.emplace_back(cp[0]);
   }
   sort(ps.begin(), ps.end()), ps.erase(unique(ps.begin(), ps.end()), ps.end());
   for(int i= ps.size(); --i;) ss.emplace_back(ps[i - 1], ps[i]);
  }
  int m= ss.size();
  u128 flg[n], all= (u128(1) << m) - 1;
  fill_n(flg, n, 0);
  for(int i= n; i--;)
   for(int j= m; j--;) flg[i]|= u128(g.in({ss[j].p, g[i]}) & g.in({ss[j].q, g[i]})) << j;
  int ans= n;
  for(int s= 1 << n; --s;) {
   int c= __builtin_popcount(s);
   if(ans <= c) continue;
   u128 f= 0;
   for(int i= n; i--;)
    if((s >> i) & 1) f|= flg[i];
   if(f == all) ans= c;
  }
  printer << ans << '\n';
 }
 return 0;
}
