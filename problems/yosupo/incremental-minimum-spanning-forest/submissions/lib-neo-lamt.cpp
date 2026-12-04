#include "pj.hpp"
// Library Checker の graph/incremental_minimum_spanning_forest を、遅延反対独占木の
// 増加 MSF (NeoLibrary の neo/base/ds/tree/LazyAntiMonopolyTree.hpp) で解く。辺を入れるたびに、
// 2 つの成分を結んだら -1、捨てたら i、差し替えたら外した辺の番号が返る。
#include "neo/base/ds/tree/LazyAntiMonopolyTree.hpp"

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  LazyAntiMonopolyTree<int> lamt(n);
  vector<int> ans(m);
  for (int i = 0; i < m; ++i) {
    int u, v, w;
    must_scan(scanf("%d %d %d", &u, &v, &w), 3);
    ans[i] = lamt.insert(u, v, w);
  }
  print_all(ans, ' ');
}
