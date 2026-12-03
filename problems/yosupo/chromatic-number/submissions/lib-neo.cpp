#include "pj.hpp"
// Library Checker の graph/chromatic_number を、NeoLibrary の
// sps::colorings_using_exactly_k_colors_num (neo/algo/count/graph/graph.hpp) で解く。
// ちょうど k 色で塗る方法の数 (色の名前は区別しない) は k >= 彩色数 で正になり、
// k < 彩色数 で 0 になるので、初めて正になる k が答え。N <= 20。
// 数は法 998244353 の剰余で持つので、真の数が法の倍数になって 0 に見える場合に備えて
// 2 つ目の法 1000000007 でも見て、どちらかで正なら正とみなす。
// 写し (yosupo_356303.cpp) は DSATUR の分枝限定で、方式が違う。
#include "neo/algo/count/graph/graph.hpp"
#include "neo/base/core/algebra/ZMod.hpp"

using Mint1 = ZMod<998244353>;
using Mint2 = ZMod<1000000007>;

signed main() {
  int n, m;
  must_scan(scanf("%d%d", &n, &m), 2);
  vector<pair<int, int>> es(m);
  for (auto& [u, v] : es) must_scan(scanf("%d%d", &u, &v), 2);
  const vector<Mint1> c1 = sps::colorings_using_exactly_k_colors_num<Mint1>(n, es);
  const vector<Mint2> c2 = sps::colorings_using_exactly_k_colors_num<Mint2>(n, es);
  int ans = 1;
  while (ans < n && c1[ans] == Mint1() && c2[ans] == Mint2()) ++ans;
  printf("%d\n", ans);
}
