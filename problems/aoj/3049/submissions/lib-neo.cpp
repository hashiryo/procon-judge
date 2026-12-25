#include <algorithm>
#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/Convex.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using R= long double;
 int N;
 in >> N;
 vector<Point<R>> qs(N);
 for(int i= 0; i < N; ++i) in >> qs[i];
 Convex ch(qs);
 int M;
 in >> M;
 vector<Point<R>> ps(M);
 for(int i= 0; i < M; i++) in >> ps[i];
 R ans= 0;
 for(int i= 0; i < M; i++) {
  Convex dh= ch;
  for(int j= 0; j < M; j++)
   if(j != i) dh= dh.cut(bisector(ps[i], ps[j]));
  for(Point p: dh) ans= max(ans, dist(p, ps[i]));
 }
 out.fixed(12), out <<ans << '\n';
 return 0;
}
