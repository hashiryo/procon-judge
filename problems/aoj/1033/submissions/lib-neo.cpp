#include <cmath>
#include <iomanip>
#include <iostream>
#include <queue>
#include <tuple>
#include <vector>
#include "neo/base/core/geo/SegmentArrangement.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 out.fixed(10);
 using R= long double;
 static constexpr R INF= 1e18;
 for(int n; in >> n && n;) {
  vector<Segment<R>> ss(n);
  for(int i= 0; i < n; ++i) in >> ss[i].p >> ss[i].q;
  SegmentArrangement sa(ss);
  Point<R> s, g;
  in >> s >> g;
  int si= sa.vertex(s), gi= sa.vertex(g);
  int m= sa.vertex_size();
  R dis[m][m + 1];
  for(int i= m; i--;) fill_n(dis[i], m + 1, INF);
  priority_queue<tuple<R, int, int>> pq;
  pq.emplace(0, si, m);
  dis[si][m]= 0;
  R ans= -1;
  while(!pq.empty()) {
   auto [d, v, p]= pq.top();
   pq.pop();
   d= -d;
   if(sgn(dis[v][p] - d) != 0) continue;
   if(v == gi) {
    ans= d;
    break;
   }
   for(int e: sa.out_edges(v)) {
    int u= sa.to_v(e);
    R nd= d;
    if(p != m) nd+= abs(angle(sa.point(v) - sa.point(p), sa.point(u) - sa.point(v)));
    if(sgn(dis[u][v] - nd) > 0) dis[u][v]= nd, pq.emplace(-nd, u, v);
   }
  }
  if(ans < 0) out << "-1" << '\n';
  else out << radian_to_degree(ans) << '\n';
 }
 return 0;
}
