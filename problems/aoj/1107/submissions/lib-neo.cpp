#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/angle.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 out.fixed(1);
 using R= long double;
 for(int N; in >> N && N;) {
  vector<Point<R>> ps(N);
  for(int i= 0; i < N; ++i) in >> ps[i];
  R ans= 0;
  vector<int> used(N);
  Point<R> cur(0, 0), d(0, 1);
  for(int i= N; i--;) {
   R mn= M_PI, dis= 1e10;
   int nx= -1;
   for(int j= N; j--;) {
    if(used[j]) continue;
    R t= angle(ps[j] - cur, d), a= dist2(cur, ps[j]);
    if(mn > t) mn= t, nx= j, dis= a;
    else if(!sgn(mn - t))
     if(dis > a) dis= a, nx= j;
   }
   d= ps[nx] - cur, cur= ps[nx], used[nx]= true, ans+= sqrt(dis);
  }
  out << ans << '\n';
 }
 return 0;
}
