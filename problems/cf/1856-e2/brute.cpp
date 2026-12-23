// 愚直解。頂点への番号の付け方を全部試し、a_u < a_lca(u, v) < a_v となる組 (u, v) の数の最大を出す。n <= 8 くらいまで。
#include <algorithm>
#include <cstdio>
#include <numeric>
#include <vector>
using namespace std;
int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  vector<int> p(n, -1), depth(n);
  for (int i = 1; i < n; ++i) {
    if (scanf("%d", &p[i]) != 1) return 1;
    depth[i] = depth[--p[i]] + 1;
  }
  vector<vector<int>> lca(n, vector<int>(n));
  for (int u = 0; u < n; ++u)
    for (int v = 0; v < n; ++v) {
      int x = u, y = v;
      while (x != y) (depth[x] >= depth[y] ? x : y) = p[depth[x] >= depth[y] ? x : y];
      lca[u][v] = x;
    }
  vector<int> a(n);
  iota(a.begin(), a.end(), 0);
  long long best = 0;
  do {
    long long c = 0;
    for (int u = 0; u < n; ++u)
      for (int v = 0; v < n; ++v) c += a[u] < a[lca[u][v]] && a[lca[u][v]] < a[v];
    best = max(best, c);
  } while (next_permutation(a.begin(), a.end()));
  printf("%lld\n", best);
}
