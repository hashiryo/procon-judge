// kattis-conquertheworld の愚直解。根を 0 にして、部分木と外の間を流れる軍の量 t を
// 状態にした木の DP。頂点 v では、子から集まる量の和 g と t の間に
// t <= x_v - y_v + g が成り立ち、余りは捨てられる。コストは辺ごとに c|t|。
// PiecewiseLinearConvex を使わないので別の考え方。O(n × 軍の和^2) なので、軍が少ないときだけ使う。
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>

int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  std::vector<std::vector<std::pair<int, int>>> adj(n);
  for (int i = 0; i < n - 1; ++i) {
    int u, v, c;
    if (scanf("%d %d %d", &u, &v, &c) != 3) return 1;
    --u, --v;
    adj[u].push_back({v, c});
    adj[v].push_back({u, c});
  }
  std::vector<int> x(n), y(n);
  for (int i = 0; i < n; ++i)
    if (scanf("%d %d", &x[i], &y[i]) != 2) return 1;
  long long total = 0;
  for (auto v : x) total += v;
  const int S = static_cast<int>(total);
  const long long INF = 1LL << 60;
  std::vector<int> order, par(n, -2), par_cost(n, 0);
  order.push_back(0);
  par[0] = -1;
  for (int i = 0; i < static_cast<int>(order.size()); ++i) {
    const int v = order[i];
    for (auto [u, c] : adj[v]) {
      if (u == par[v]) continue;
      par[u] = v;
      par_cost[u] = c;
      order.push_back(u);
    }
  }
  std::vector<std::vector<long long>> dp(n);
  std::vector<long long> h, nh;
  for (int idx = n - 1; idx >= 0; --idx) {
    const int v = order[idx];
    h.assign(2 * S + 1, INF);
    h[S] = 0;
    for (auto [u, c] : adj[v]) {
      if (u == par[v]) continue;
      nh.assign(2 * S + 1, INF);
      for (int gi = 0; gi <= 2 * S; ++gi) {
        if (h[gi] == INF) continue;
        for (int ti = 0; ti <= 2 * S; ++ti) {
          if (dp[u][ti] == INF) continue;
          const int sum = gi + ti - S;
          if (sum < 0 || sum > 2 * S) continue;
          nh[sum] = std::min(nh[sum], h[gi] + dp[u][ti]);
        }
      }
      h.swap(nh);
    }
    dp[v].assign(2 * S + 1, INF);
    // 後ろからの最小を取っておく。
    std::vector<long long> suf(2 * S + 2, INF);
    for (int gi = 2 * S; gi >= 0; --gi) suf[gi] = std::min(suf[gi + 1], h[gi]);
    for (int ti = 0; ti <= 2 * S; ++ti) {
      const int t = ti - S;
      // t <= x_v - y_v + g より g >= t - (x_v - y_v)
      long long bound = static_cast<long long>(t) - (x[v] - y[v]);
      int gi = bound <= -S ? 0 : bound >= S ? 2 * S : static_cast<int>(bound) + S;
      if (bound > S || suf[gi] == INF) continue;
      long long cost = (v == 0 ? 0 : static_cast<long long>(par_cost[v]) * std::llabs(t));
      dp[v][ti] = suf[gi] + cost;
    }
  }
  printf("%lld\n", dp[0][S]);
}
