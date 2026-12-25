#include <cmath>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/angle.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Real= long double;
 using P= Point<int>;
 auto contain= [&](const P& h, Real l, Real r, int a) {
  if(norm2(h) > a * a) return false;
  auto theta= angle(h);
  if(0 <= sgn(theta - l) && sgn(theta - r) <= 0) return true;
  if(0 <= sgn(theta - l - M_PI * 2) && sgn(theta - r - M_PI * 2) <= 0) return true;
  if(0 <= sgn(theta - l + M_PI * 2) && sgn(theta - r + M_PI * 2) <= 0) return true;
  return false;
 };
 for(int H, R; in >> H >> R && H;) {
  vector<P> h(H);
  for(int i= 0; i < H; ++i) in >> h[i];
  int U, M, S;
  Real du, dm, ds;
  in >> U >> M >> S >> du >> dm >> ds;
  du= degree_to_radian(du), dm= degree_to_radian(dm), ds= degree_to_radian(ds);
  vector<P> u(U), m(M), s(S);
  for(int i= 0; i < U; ++i) in >> u[i];
  for(int i= 0; i < M; ++i) in >> m[i];
  for(int i= 0; i < S; ++i) in >> s[i];
  Real w[R];
  int a[R];
  for(int i= 0; i < R; ++i) in >> w[i] >> a[i], w[i]= degree_to_radian(w[i]);
  vector<int> ans;
  int mx= 0;
  for(int i= 0; i < H; ++i) {
   int cnt= 0;
   for(int j= R; j--;) {
    if(!contain(h[i], w[j] - du / 2, w[j] + du / 2, a[j])) continue;
    bool isok= true;
    for(int k= U; k--;) isok&= !contain(h[i] - u[k], w[j] - du / 2, w[j] + du / 2, a[j]);
    for(int k= M; k--;) isok&= !contain(h[i] - m[k], w[j] - dm / 2, w[j] + dm / 2, a[j]);
    for(int k= S; k--;) isok&= !contain(h[i] - s[k], w[j] - ds / 2, w[j] + ds / 2, a[j]);
    cnt+= isok;
   }
   if(mx == cnt) ans.push_back(i + 1);
   else if(mx < cnt) mx= cnt, ans= {i + 1};
  }
  if(mx)
   for(int i= 0, e= ans.size(); i < e; ++i) out << ans[i] << " \n"[i == e - 1];
  else out << "NA" << '\n';
 }
 return 0;
}
