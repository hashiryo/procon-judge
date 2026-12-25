// 重み付き (グラフ的 + 横断)。NeoLibrary の weighted_matroid_intersection と、GraphicMatroid、TransversalMatroid
// (直せる辺を左、作業員を右に置いた二部グラフ) を使い、直す辺の数 k ごとの最大を出す。
#include <iostream>
#include <vector>
#include <array>
#include <cmath>
#include "neo/algo/optimize/matroid/matroid_intersection.hpp"
#include "neo/base/core/matroid/matroids.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n, m;
 in >> n >> m;
 vector<long long> a(n), cost(m);
 for(int i= 0; i < n; ++i) in >> a[i];
 vector<array<int, 2>> es(m);
 for(int i= 0; i < m; ++i) {
  int u, v;
  in >> u >> v, --u, --v;
  es[i]= {u, v};
  cost[i]= sqrt(a[u] + a[v]);
 }
 int w;
 in >> w;
 vector<array<int, 2>> be;
 for(int i= 0; i < w; ++i) {
  int x;
  in >> x;
  for(int j= 0; j < x; ++j) {
   int b;
   in >> b, --b;
   be.push_back({b, i});
  }
 }
 auto [best, I]= weighted_matroid_intersection(GraphicMatroid(n, es), TransversalMatroid(m, w, be), cost);
 for(int i= 1; i < n; ++i) out << (i > 1 ? " " : "") << (i < (int)best.size() ? best[i] : -1);
 out << '\n';
 return 0;
}
