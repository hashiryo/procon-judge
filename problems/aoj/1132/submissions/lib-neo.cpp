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
 int N;
 while(in >> N && N) {
  vector<Point<R>> ps(N);
  for(auto& p: ps) in >> p;
  int ans= 1;
  for(int i= N; i--;)
   for(int j= i; j--;)
    for(const auto& o: cross_points(Circle<R>(ps[i], 1), Circle<R>(ps[j], 1))) {
     Circle<R> c(o, 1);
     int cnt= 0;
     for(const auto& p: ps) cnt+= c.where(p) != -1;
     ans= max(ans, cnt);
    }
  out << ans << '\n';
 }
 return 0;
}
