#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/Circle.hpp"
#include "neo/base/core/geo/Polygon.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using R= long double;
 out.fixed(12);
 for(int n, w; in >> n >> w && n;) {
  vector<Point<R>> ps(n);
  vector<R> h(n);
  for(int i= 0; i < n; ++i) in >> ps[i] >> h[i];
  auto rad= [&](R r, R hei) { return r <= hei ? r : std::sqrt(hei * (2 * r - hei)); };
  auto check= [&](R r) {
   R ma= rad(r, w);
   if(ma >= 50) return false;
   Polygon<R> g({{ma, ma}, {100 - ma, ma}, {100 - ma, 100 - ma}, {ma, 100 - ma}});
   vector<Circle<R>> cs(n);
   for(int i= 0; i < n; i++) cs[i]= {ps[i], rad(r, h[i])};
   vector<Point<R>> cps;
   for(auto& p: g) cps.push_back(p);
   for(auto& e: g.edges())
    for(auto& c: cs)
     for(auto& p: cross_points(e, c)) cps.push_back(p);
   for(int i= n; i--;)
    for(int j= i; j--;)
     for(auto& p: cross_points(cs[i], cs[j])) cps.push_back(p);
   for(auto& p: cps) {
    bool isok= g.where(p) != -1;
    for(auto& c: cs) isok&= c.where(p) != 1;
    if(isok) return true;
   }
   return false;
  };
  R low= 0, high= 1000;
  for(int cnt= 100; cnt--;) {
   if(R mid= (low + high) / 2; check(mid)) low= mid;
   else high= mid;
  }
  out << low << '\n';
 }
 return 0;
}
