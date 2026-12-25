#include <algorithm>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/Circle.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using R= long double;
 for(int N; in >> N && N;) {
  vector<Circle<R>> cs(2 * N);
  for(int i= 0; i < N; ++i) {
   Point<R> o;
   R r, m;
   in >> o >> r >> m;
   cs[i]= {o, r}, cs[i + N]= {o, r + m};
  }
  vector<Line<R>> ls;
  for(int i= 2 * N; i--;)
   for(int j= i; j--;)
    for(const auto& l: common_tangent(cs[i], cs[j])) ls.push_back(l);
  int ans= 1;
  for(const auto& l: ls) {
   int cnt= 0;
   for(int i= N; i--;) cnt+= cs[i].where(l) != 1 && cs[i + N].where(l) != -1;
   ans= max(ans, cnt);
  }
  out << ans << '\n';
 }
 return 0;
}
