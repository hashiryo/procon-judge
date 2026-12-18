// NeoLibrary の Convex の where (O(log N)) を使う提出。B の頂点がすべて A の内側なら YES。
#include <iostream>
#include <vector>
#include "neo/base/core/geo/Convex.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int n;
 cin >> n;
 vector<Point<long long>> a(n);
 for(auto& p: a) cin >> p;
 Convex<long long> cv(std::move(a));
 int m;
 cin >> m;
 bool ok = true;
 for(int i= 0; i < m; ++i) {
  Point<long long> p;
  cin >> p;
  ok &= cv.where(p) == 1;
 }
 cout << (ok ? "YES" : "NO") << '\n';
 return 0;
}
