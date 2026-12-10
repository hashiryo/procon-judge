// codechef-CZMG17 の愚直解。工場 i の注文 A_i を始点、工場 j の製造力 B_j を終点にした
// 最小費用流。i から i+1 へ費用 D_i で運び、j で作ると費用 C_j。A の和だけ流せなければ -1。
// 区分線形な凸関数を使わないので、PiecewiseLinearConvex とは別の考え方になる。
// O(流した回数 × 辺の数 × log 頂点数) で、増やすたびに少なくとも 1 本の辺が飽和する。
#include <algorithm>
#include <cstdio>
#include <queue>
#include <utility>
#include <vector>

struct MinCostFlow {
  struct Edge {
    int to, rev, cap;
    long long cost;
  };
  std::vector<std::vector<Edge>> g;
  explicit MinCostFlow(int n) : g(n) {}
  void add_edge(int from, int to, int cap, long long cost) {
    g[from].push_back({to, static_cast<int>(g[to].size()), cap, cost});
    g[to].push_back({from, static_cast<int>(g[from].size()) - 1, 0, -cost});
  }
  // s から t へ f だけ流したときの (流せた量, 最小費用)。
  std::pair<long long, long long> flow(int s, int t, long long f) {
    const int n = static_cast<int>(g.size());
    const long long INF = 1LL << 62;
    std::vector<long long> pot(n, 0), dist(n);
    std::vector<int> prevv(n), preve(n);
    long long total = 0;
    while (f > 0) {
      std::fill(dist.begin(), dist.end(), INF);
      dist[s] = 0;
      std::priority_queue<std::pair<long long, int>, std::vector<std::pair<long long, int>>,
                          std::greater<std::pair<long long, int>>>
          pq;
      pq.push({0, s});
      while (!pq.empty()) {
        auto [d, v] = pq.top();
        pq.pop();
        if (dist[v] < d) continue;
        for (int i = 0; i < static_cast<int>(g[v].size()); ++i) {
          const Edge& e = g[v][i];
          if (e.cap == 0) continue;
          long long nd = d + e.cost + pot[v] - pot[e.to];
          if (nd < dist[e.to]) {
            dist[e.to] = nd;
            prevv[e.to] = v, preve[e.to] = i;
            pq.push({nd, e.to});
          }
        }
      }
      if (dist[t] == INF) break;
      for (int v = 0; v < n; ++v)
        if (dist[v] < INF) pot[v] += dist[v];
      long long add = f;
      for (int v = t; v != s; v = prevv[v]) add = std::min(add, static_cast<long long>(g[prevv[v]][preve[v]].cap));
      f -= add;
      total += add * pot[t];
      for (int v = t; v != s; v = prevv[v]) {
        Edge& e = g[prevv[v]][preve[v]];
        e.cap -= static_cast<int>(add);
        g[v][e.rev].cap += static_cast<int>(add);
      }
    }
    return {f, total};
  }
};

int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  std::vector<int> a(n), b(n), c(n);
  for (auto& x : a)
    if (scanf("%d", &x) != 1) return 1;
  for (auto& x : b)
    if (scanf("%d", &x) != 1) return 1;
  for (auto& x : c)
    if (scanf("%d", &x) != 1) return 1;
  std::vector<int> d(std::max(0, n - 1));
  for (auto& x : d)
    if (scanf("%d", &x) != 1) return 1;
  long long total = 0;
  for (auto x : a) total += x;
  // 頂点: 0 が入口、1..n が工場、n+1 が出口。
  MinCostFlow mcf(n + 2);
  const int s = 0, t = n + 1;
  for (int i = 0; i < n; ++i) {
    mcf.add_edge(s, i + 1, a[i], 0);
    mcf.add_edge(i + 1, t, b[i], c[i]);
    if (i + 1 < n) mcf.add_edge(i + 1, i + 2, 1000000000, d[i]);
  }
  auto [rest, cost] = mcf.flow(s, t, total);
  if (rest > 0)
    printf("-1\n");
  else
    printf("%lld\n", cost);
}
