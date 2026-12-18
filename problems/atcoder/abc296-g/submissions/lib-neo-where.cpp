// 凸多角形を 1 つ作り、点の内外を Convex::where (O(log N)) で答える。
// 今の lib-neo.cpp は IncrementalConvexHull::where で、std::set の lower_bound を 2 回使う。
#include <iostream>
#include "neo/base/core/geo/Convex.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N;
 cin >> N;
 vector<Point<int>> ps(N);
 for(auto& p: ps) cin >> p;
 Convex<int> cv(ps);
 int Q;
 cin >> Q;
 while(Q--) {
  Point<int> p;
  cin >> p;
  int ans= cv.where(p);
  cout << (ans > 0 ? "IN" : ans < 0 ? "OUT" : "ON") << '\n';
 }
 return 0;
}
