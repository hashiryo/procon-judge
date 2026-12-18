#pragma once
// 素直な Held–Karp。dp[S][v] を 2^n 個の S すべてについて持ち、S の頂点を 1 つずつ足す。
int solve(int n, const vector<vector<int>> &dist) {
  const int INF = 1 << 29;
  if (n <= 1) return 0;
  const int full = (1 << n) - 1;
  vector<int> dp((size_t)(1 << n) * n, INF);
  dp[(size_t)1 * n + 0] = 0;  // S = {0}、v = 0
  for (int S = 1; S <= full; ++S) {
    if (!(S & 1)) continue;
    for (int v = 1; v < n; ++v) {
      if (!(S >> v & 1)) continue;
      const int prev = S ^ (1 << v);
      int best = INF;
      for (int u = 0; u < n; ++u) {
        if (!(prev >> u & 1)) continue;
        const int cur = dp[(size_t)prev * n + u];
        if (cur >= INF || dist[u][v] >= INF) continue;
        best = min(best, cur + dist[u][v]);
      }
      dp[(size_t)S * n + v] = best;
    }
  }
  int ans = INF;
  for (int v = 1; v < n; ++v) {
    const int cur = dp[(size_t)full * n + v];
    if (cur < INF && dist[v][0] < INF) ans = min(ans, cur + dist[v][0]);
  }
  return ans >= INF ? -1 : ans;
}
