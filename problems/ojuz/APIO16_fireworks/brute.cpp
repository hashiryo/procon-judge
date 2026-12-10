// ojuz-APIO16_fireworks の愚直解。点火点を 0 にして、各頂点の点火点からの距離 d を
// 0 から S まで試す木の DP。火薬はすべて同じ距離 S にし、辺は d_child >= d_parent (長さは
// 0 以上) で、費用は |(d_child - d_parent) - C|。S を全部試して最小を取る。
// PiecewiseLinearConvex を使わないので別の考え方。O((N+M) × S^2) なので、小さいときだけ使う。
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

int main() {
  int n, m;
  if (scanf("%d %d", &n, &m) != 2) return 1;
  const int V = n + m;
  std::vector<std::vector<std::pair<int, int>>> adj(V);
  int total_c = 0;
  for (int i = 1; i < V; ++i) {
    int p, c;
    if (scanf("%d %d", &p, &c) != 2) return 1;
    --p;
    adj[p].push_back({i, c});
    adj[i].push_back({p, c});
    total_c += c;
  }
  // 根から訪問順を作る。
  std::vector<int> order, par(V, -2), par_cost(V, 0);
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
  // 火薬 (n 以上) は葉。それ以外は子を持つ。
  std::vector<char> is_leaf(V, true);
  for (int i = 1; i < static_cast<int>(order.size()); ++i) is_leaf[par[order[i]]] = false;
  const long long INF = 1LL << 60;
  long long ans = INF;
  for (int S = 0; S <= total_c; ++S) {
    std::vector<std::vector<long long>> f(V);
    for (int idx = V - 1; idx >= 0; --idx) {
      const int v = order[idx];
      f[v].assign(S + 1, INF);
      if (is_leaf[v]) {
        f[v][S] = 0;
        continue;
      }
      for (int d = 0; d <= S; ++d) {
        long long cur = 0;
        bool ok = true;
        for (auto [u, c] : adj[v]) {
          if (u == par[v]) continue;
          long long best = INF;
          for (int e = d; e <= S; ++e) {
            if (f[u][e] == INF) continue;
            best = std::min(best, f[u][e] + std::llabs((e - d) - c));
          }
          if (best == INF) {
            ok = false;
            break;
          }
          cur += best;
        }
        if (ok) f[v][d] = cur;
      }
    }
    for (int d = 0; d <= S; ++d) ans = std::min(ans, f[0][d]);
  }
  printf("%lld\n", ans);
}
