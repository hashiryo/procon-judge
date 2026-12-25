// abc394-g の愚直解。クエリごとに、階段を使う階 t を二分探索し、F >= t の区画だけを通って始点から終点へ
// 着けるかを幅優先で確かめる。再構成木を作らずに 1 つの質問ずつ独立に答えるので、提出とは別の考え方になる。
// O(Q log F · HW) なので、小さい街でだけ使う。
#include <algorithm>
#include <cstdio>
#include <vector>

int main() {
  int h, w;
  if (scanf("%d %d", &h, &w) != 2) return 1;
  const int n = h * w;
  std::vector<int> f(n);
  int max_f = 0;
  for (int i = 0; i < n; ++i) {
    if (scanf("%d", &f[i]) != 1) return 1;
    max_f = std::max(max_f, f[i]);
  }
  std::vector<int> vis(n, 0), que(n);
  int stamp = 0;
  auto reachable = [&](int s, int t, int floor) -> bool {
    if (f[s] < floor || f[t] < floor) return false;
    ++stamp;
    int head = 0, tail = 0;
    vis[s] = stamp;
    que[tail++] = s;
    while (head < tail) {
      const int v = que[head++];
      if (v == t) return true;
      const int r = v / w, c = v % w;
      if (r > 0 && vis[v - w] != stamp && f[v - w] >= floor) vis[v - w] = stamp, que[tail++] = v - w;
      if (r + 1 < h && vis[v + w] != stamp && f[v + w] >= floor) vis[v + w] = stamp, que[tail++] = v + w;
      if (c > 0 && vis[v - 1] != stamp && f[v - 1] >= floor) vis[v - 1] = stamp, que[tail++] = v - 1;
      if (c + 1 < w && vis[v + 1] != stamp && f[v + 1] >= floor) vis[v + 1] = stamp, que[tail++] = v + 1;
    }
    return false;
  };
  int q;
  if (scanf("%d", &q) != 1) return 1;
  while (q--) {
    int a, b, y, c, d, z;
    if (scanf("%d %d %d %d %d %d", &a, &b, &y, &c, &d, &z) != 6) return 1;
    const int s = (a - 1) * w + b - 1, t = (c - 1) * w + d - 1;
    const int lower = std::min(y, z);
    int lo = 1, hi = max_f, best = 0;
    while (lo <= hi) {
      const int mid = lo + (hi - lo) / 2;
      if (reachable(s, t, mid)) {
        best = mid;
        lo = mid + 1;
      } else {
        hi = mid - 1;
      }
    }
    printf("%lld\n", (long long)y + z - 2LL * std::min(lower, best));
  }
}
