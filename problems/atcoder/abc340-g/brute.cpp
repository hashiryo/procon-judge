// abc340-g の愚直解。頂点の部分集合を全部試し、誘導部分グラフが木 (連結) で、次数 1 の色が
// そろっているものを数える。O(2^N * N) なので、gen.py の seed 1000 以上 (N <= 16) でだけ使う。
#include <cstdio>
#include <vector>

using namespace std;

int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  vector<int> a(n);
  for (auto &x : a)
    if (scanf("%d", &x) != 1) return 1;
  vector<vector<int>> adj(n);
  for (int i = 1; i < n; ++i) {
    int u, v;
    if (scanf("%d %d", &u, &v) != 2) return 1;
    --u, --v;
    adj[u].push_back(v);
    adj[v].push_back(u);
  }
  long long ans = 0;
  const int full = 1 << n;
  vector<int> deg(n);
  for (int mask = 1; mask < full; ++mask) {
    int cnt = 0, edges = 0;
    for (int v = 0; v < n; ++v) deg[v] = 0;
    for (int v = 0; v < n; ++v)
      if (mask >> v & 1) {
        ++cnt;
        for (int u : adj[v])
          if (mask >> u & 1) ++deg[v];
        edges += deg[v];
      }
    // 木 (連結) は、頂点 n' 個で辺が n' - 1 本のときだけ。森で辺が n'-1 本なら連結。
    if (edges / 2 != cnt - 1) continue;
    int leaf_color = -1;
    bool ok = true;
    for (int v = 0; v < n && ok; ++v)
      if ((mask >> v & 1) && deg[v] == 1) {
        if (leaf_color < 0) leaf_color = a[v];
        else if (leaf_color != a[v]) ok = false;
      }
    if (ok) ++ans;
  }
  printf("%lld\n", ans % 998244353);
  return 0;
}
