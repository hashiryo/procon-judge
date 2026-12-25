// 凸多角形を 1 つ作り、点の内外を Convex::where (O(log N)) で答える。
// 今の lib-neo.cpp は IncrementalConvexHull::where で、std::set の lower_bound を 2 回使う。
#include <iostream>
#include "neo/base/core/geo/Convex.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<Point<int>> ps(N);
 for(auto& p: ps) in >> p;
 Convex<int> cv(ps);
 int Q;
 in >> Q;
 while(Q--) {
  Point<int> p;
  in >> p;
  int ans= cv.where(p);
  out << (ans > 0 ? "IN" : ans < 0 ? "OUT" : "ON") << '\n';
 }
 return 0;
}
