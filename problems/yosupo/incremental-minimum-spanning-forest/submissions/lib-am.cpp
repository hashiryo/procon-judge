#include "pj.hpp"
// Library Checker の graph/incremental_minimum_spanning_forest を、遅延反対独占木の
// 増加 MSF (problems/_shared/lct/incremental_msf.hpp) で解く。辺を入れるたびに、
// 2 つの成分を結んだら -1、捨てたら i、差し替えたら外した辺の番号が返る。
#include "_shared/lct/incremental_msf.hpp"

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  IncrementalMsf<int> msf(n);
  vector<int> ans(m);
  for (int i = 0; i < m; ++i) {
    int u, v, w;
    must_scan(scanf("%d %d %d", &u, &v, &w), 3);
    ans[i] = msf.insert(u, v, w);
  }
  print_all(ans, ' ');
}
