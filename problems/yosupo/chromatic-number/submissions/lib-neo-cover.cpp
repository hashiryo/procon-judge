#include "pj.hpp"
// Library Checker の graph/chromatic_number を、NeoLibrary の chromatic_number
// (neo/algo/count/graph/chromatic_number.hpp) で解く。独立集合の数 I(S) を 2^n の DP で求め、
// k 個の独立集合で V を覆う組の数 Σ_S (−1)^{n−|S|} I(S)^k が 0 でない最小の k を 3 から探す。
// 和は法 2^61 − 1 の剰余で見る。辺が無ければ 1、二部グラフなら 2、完全グラフなら n を先に返す。
// 写し (yosupo_356303.cpp) は DSATUR の分枝限定で、方式が違う。
#include "neo/algo/count/graph/chromatic_number.hpp"

signed main() {
  int n, m;
  must_scan(scanf("%d%d", &n, &m), 2);
  vector<pair<int, int>> es(m);
  for (auto& [u, v] : es) must_scan(scanf("%d%d", &u, &v), 2);
  const vector<int> ans = {chromatic_number(n, es)};
  print_all(ans);
}
