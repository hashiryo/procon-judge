#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <utility>
#include <vector>
#include "neo/base/core/geo/Circle.hpp"
#include "neo/base/core/geo/angle.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner scanner;
Printer printer;
signed main() {
 printer.fixed(10);
 using R= long double;
 for(int n; scanner >> n && n;) {
  vector<Circle<R>> cs(n);
  for(int i= 0; i < n; ++i) scanner >> cs[i].o >> cs[i].r;
  R ans= 0;
  for(int i= n; i--;) {
   bool isok= true;
   vector<R> a{-M_PI, M_PI};
   vector<pair<R, R>> query;
   for(int j= n; j--;) {
    if(i == j) continue;
    if(cs[j].in(cs[i])) {
     isok= false;
     break;
    }
    auto cp= cross_points(cs[i], cs[j]);
    if(cp.size() == 2) {
     auto l= normalize_radian(angle(cp[0] - cs[i].o));
     auto r= normalize_radian(angle(cp[1] - cs[i].o));
     query.emplace_back(l, r);
     a.emplace_back(l), a.emplace_back(r);
    }
   }
   if(!isok) continue;
   sort(a.begin(), a.end()), a.erase(unique(a.begin(), a.end()), a.end());
   auto id= [&](R x) { return int(lower_bound(a.begin(), a.end(), x) - a.begin()); };
   int m= a.size() - 1;
   vector<int> sum(m + 1);
   for(auto [l, r]: query) {
    ++sum[id(l)], --sum[id(r)];
    if(l > r) ++sum[0], --sum[m];
   }
   for(int j= 0; j < m; ++j) sum[j + 1]+= sum[j];
   for(int j= 0; j < m; ++j)
    if(sum[j] == 0) ans+= (a[j + 1] - a[j]) * cs[i].r;
  }
  printer << ans << '\n';
 }
 return 0;
}
