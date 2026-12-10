// codechef-TANGLINGTREE の愚直解。根から葉への向きで、頂点の値 A_v を 0 から max R まで
// 全部試す木の DP。子の値 b は親との辺の制限 R から b <= R - a と決まる。
// PiecewiseLinearConvex を使わないので別の考え方。O(N × (max R)^2) なので、R が小さい
// ときだけ使う (N は 10 まで、R は 10 までの入力を出す決まり)。
#include <algorithm>
#include <cstdio>
#include <vector>

int main() {
  int t;
  if (scanf("%d", &t) != 1) return 1;
  while (t--) {
    int n;
    if (scanf("%d", &n) != 1) return 1;
    std::vector<int> w(n);
    for (auto& x : w)
      if (scanf("%d", &x) != 1) return 1;
    std::vector<std::vector<std::pair<int, int>>> adj(n);
    int amax = 1;
    for (int i = 0; i < n - 1; ++i) {
      int u, v, r;
      if (scanf("%d %d %d", &u, &v, &r) != 3) return 1;
      --u, --v;
      adj[u].push_back({v, r});
      adj[v].push_back({u, r});
      amax = std::max(amax, r);
    }
    const long long NEG = -(1LL << 60);
    std::vector<std::vector<long long>> f(n);
    // 訪問順を根から作る。
    std::vector<int> order, parent(n, -2);
    order.push_back(0);
    parent[0] = -1;
    for (int i = 0; i < static_cast<int>(order.size()); ++i) {
      int v = order[i];
      for (auto [u, r] : adj[v]) {
        if (u == parent[v]) continue;
        parent[u] = v;
        order.push_back(u);
      }
    }
    for (int idx = n - 1; idx >= 0; --idx) {
      int v = order[idx];
      f[v].assign(amax + 1, NEG);
      for (int a = 0; a <= amax; ++a) {
        long long cur = static_cast<long long>(w[v]) * a;
        bool ok = true;
        for (auto [u, r] : adj[v]) {
          if (u == parent[v]) continue;
          int lim = std::min(amax, r - a);
          if (lim < 0) {
            ok = false;
            break;
          }
          long long best = NEG;
          for (int b = 0; b <= lim; ++b) best = std::max(best, f[u][b]);
          if (best == NEG) {
            ok = false;
            break;
          }
          cur += best;
        }
        if (ok) f[v][a] = cur;
      }
    }
    long long ans = 0;
    for (int a = 0; a <= amax; ++a) ans = std::max(ans, f[0][a]);
    printf("%lld\n", ans);
  }
}
