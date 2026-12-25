// past202004-o の愚直解。辺 i を含む最小全域木を、辺 i の両端を先に同じ成分へ入れてから
// 残りの辺を重みの順に Kruskal で足して作る。辺ごとに全域木を作り直すので O(M^2 α(N) + M^2 log M) になり、
// 小さいグラフでだけ使う。
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <numeric>
#include <vector>

struct DSU {
  std::vector<int> p;
  explicit DSU(int n) : p(n, -1) {}
  int root(int x) {
    while (p[x] >= 0) x = p[x] = p[p[x]] >= 0 ? p[p[x]] : p[x];
    return x;
  }
  bool unite(int a, int b) {
    a = root(a), b = root(b);
    if (a == b) return false;
    if (p[a] > p[b]) std::swap(a, b);
    p[a] += p[b], p[b] = a;
    return true;
  }
  bool same(int a, int b) { return root(a) == root(b); }
};

int main() {
  int n, m;
  if (scanf("%d %d", &n, &m) != 2) return 1;
  std::vector<int> a(m), b(m);
  std::vector<std::int64_t> c(m);
  for (int i = 0; i < m; ++i) {
    if (scanf("%d %d %lld", &a[i], &b[i], &c[i]) != 3) return 1;
    --a[i], --b[i];
  }
  std::vector<int> order(m);
  std::iota(order.begin(), order.end(), 0);
  std::sort(order.begin(), order.end(), [&](int i, int j) { return c[i] != c[j] ? c[i] < c[j] : i < j; });
  for (int forced = 0; forced < m; ++forced) {
    DSU dsu(n);
    dsu.unite(a[forced], b[forced]);
    std::int64_t total = c[forced];
    for (const int i : order) {
      if (i == forced) continue;
      if (dsu.unite(a[i], b[i])) total += c[i];
    }
    printf("%lld\n", total);
  }
}
