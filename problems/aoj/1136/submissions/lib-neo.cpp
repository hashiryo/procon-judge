#include <algorithm>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/angle.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using P= Point<int>;
 auto rot= rotate90(P(0, 0));
 for(int n; in >> n && n;) {
  vector<vector<P>> ss0;
  {
   int m;
   in >> m;
   vector<P> ps(m);
   for(int j= 0; j < m; ++j) in >> ps[j];
   for(int j= m; j--;) ps[j]-= ps[0];
   for(int k= 4; k--;) {
    ss0.push_back(ps);
    for(int j= m; j--;) ps[j]= rot(ps[j]);
   }
   for(int j= 0; j < m; ++j) ps[j]-= ps[m - 1];
   reverse(ps.begin(), ps.end());
   for(int k= 4; k--;) {
    ss0.push_back(ps);
    for(int j= m; j--;) ps[j]= rot(ps[j]);
   }
  }
  for(int i= 1; i <= n; ++i) {
   int m;
   in >> m;
   vector<P> ps(m);
   for(int j= 0; j < m; ++j) in >> ps[j];
   for(int j= m; j--;) ps[j]-= ps[0];
   bool isok= false;
   for(const auto& qs: ss0)
    if(qs == ps) isok= true;
   if(isok) out << i << '\n';
  }
  out << "+++++" << '\n';
 }
 return 0;
}
