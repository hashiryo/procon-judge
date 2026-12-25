#include <iostream>
#include <vector>
#include "neo/base/core/geo/Point.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using K= long long;
 int N;
 in >> N;
 vector<Point<K>> ps(N);
 for(auto& p: ps) in >> p;
 int M;
 in >> M;
 vector<Point<K>> ts(M);
 for(auto& t: ts) in >> t;
 vector<wide_t<K>> lim(N);
 for(int e= 0; e < N; ++e) {
  Point<K> d= ps[(e + 1) % N] - ps[e];
  lim[e]= -(wide_t<K>(1) << 120);
  for(const auto& t: ts) lim[e]= max(lim[e], cross(d, t));
 }
 int Q;
 in >> Q;
 while(Q--) {
  Point<K> q;
  in >> q;
  bool ok= true;
  for(int e= 0; e < N && ok; ++e) {
   Point<K> d= ps[(e + 1) % N] - ps[e];
   ok= cross(d, q - ps[e]) >= lim[e];
  }
  out << (ok ? "Yes" : "No") << '\n';
 }
 return 0;
}
