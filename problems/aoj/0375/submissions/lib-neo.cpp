#include <iomanip>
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
 printer.fixed(10);
 Point<R> s, g;
 scanner >> s >> g;
 int N;
 scanner >> N;
 vector<Point<R>> ps(N);
 for(int i= 0; i < N; ++i) scanner >> ps[i];
 Polygon<R> h(ps);
 for(const auto& e: h.edges()) {
  auto cp= cross_points(e, Segment(s, reflect(line_through(e.p, e.q))(g)));
  if(cp.size()) ps.push_back(cp[0]);
 }
 int M= ps.size();
 R d[M + 2][M + 2];
 for(int i= M + 2; i--;) fill_n(d[i], M + 2, 1e18), d[i][i]= 0;
 for(int i= M; i--;)
  for(int j= M; j--;)
   if(h.out({ps[i], ps[j]})) d[i][j]= d[j][i]= dist(ps[i], ps[j]);
 for(int i= M; i--;) {
  if(h.out({ps[i], s})) d[M][i]= dist(ps[i], s);
  if(h.out({ps[i], g})) d[i][M + 1]= dist(ps[i], g);
 }
 for(int k= M + 2; k--;)
  for(int i= M + 2; i--;)
   for(int j= M + 2; j--;) d[i][j]= min(d[i][j], d[i][k] + d[k][j]);
 printer << d[M][M + 1] << '\n';
 return 0;
}
