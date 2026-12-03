#include "pj.hpp"
// Library Checker の graph/incremental_minimum_spanning_forest を、NeoLibrary の
// LinkCutTree (neo/base/ds/tree/LinkCutTree.hpp) で解く。
// 森の頂点と、生きた辺それぞれを Link-Cut Tree のノードにする。頂点の値は (-1, -1)、
// 辺の値は (重み, 辺の番号) で、道の積を重みの最大にする。新しい辺 (s, t, w) で
//   s と t が別の木なら、辺のノードを挟んで結ぶ (答え -1)。
//   同じ木なら、道 s-t でいちばん重い辺 e を取り、w < 重み e なら e を切り離して
//   新しい辺に差し替え (答え e)、そうでなければ捨てる (答え i)。
// N <= 5*10^5、M <= 10^6。写し (yosupo_403010.cpp) は canard の Link-Cut Tree で、
// 方式は同じ (道の最大の辺で入れ替える)。
#include "neo/base/ds/tree/LinkCutTree.hpp"

namespace {

// 道の積は (重み, 辺の番号) の最大。頂点は重み -1 なので、道に辺が 1 本でもあれば選ばれない。
struct MaxEdge {
  using T = pair<long long, int>;
  using commute = void;
  static T ti() { return {-1, -1}; }
  static T op(const T& a, const T& b) { return a.first >= b.first ? a : b; }
};

}  // namespace

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  vector<int> eu(m), ev(m), ew(m);
  for (int i = 0; i < m; ++i) must_scan(scanf("%d %d %d", &eu[i], &ev[i], &ew[i]), 3);
  LinkCutTree<MaxEdge> lct(n + m);  // 頂点 0..n-1、辺 i のノードは n+i
  for (int v = 0; v < n; ++v) lct.init_value(v, {-1, -1});
  vector<int> ans(m);
  for (int i = 0; i < m; ++i) {
    const int s = eu[i], t = ev[i];
    if (s == t) {
      ans[i] = i;  // 自己ループは必ず捨てる
    } else if (!lct.connected(s, t)) {
      lct.init_value(n + i, {ew[i], i});
      lct.link(s, n + i), lct.link(t, n + i);
      ans[i] = -1;
    } else {
      const auto mx = lct.prod(s, t);
      if (mx.first > ew[i]) {  // 道のいちばん重い辺と入れ替える
        const int e = mx.second;
        lct.cut(eu[e], n + e), lct.cut(ev[e], n + e);
        lct.init_value(n + i, {ew[i], i});
        lct.link(s, n + i), lct.link(t, n + i);
        ans[i] = e;
      } else {  // 新しい辺のほうが重いので捨てる
        ans[i] = i;
      }
    }
  }
  print_all(ans, ' ');
}
