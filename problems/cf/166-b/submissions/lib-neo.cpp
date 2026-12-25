// NeoLibrary の Convex の where (O(log N)) を使う提出。B の頂点がすべて A の内側なら YES。
#include <iostream>
#include <vector>
#include "neo/base/core/geo/Convex.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n;
 in >> n;
 vector<Point<long long>> a(n);
 for(auto& p: a) in >> p;
 Convex<long long> cv(std::move(a));
 int m;
 in >> m;
 bool ok = true;
 for(int i= 0; i < m; ++i) {
  Point<long long> p;
  in >> p;
  ok &= cv.where(p) == 1;
 }
 out << (ok ? "YES" : "NO") << '\n';
 return 0;
}
