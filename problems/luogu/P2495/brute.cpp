// luogu-P2495 の愚直解。クエリごとに切る辺の集合を全部試し、キーが根 1 から切り離される中で
// 重みの和が最小のものを出す。O(2^(N-1) * (N + K)) なので、gen.py の seed 1000 以上 (N <= 11) でだけ使う。
#include <climits>
#include <cstdio>
#include <numeric>
#include <vector>

using namespace std;

int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  vector<int> eu(n - 1), ev(n - 1);
  vector<long long> ew(n - 1);
  for (int i = 0; i < n - 1; ++i) {
    int u, v;
    long long w;
    if (scanf("%d %d %lld", &u, &v, &w) != 3) return 1;
    --u, --v;
    eu[i] = u, ev[i] = v, ew[i] = w;
  }
  int m;
  if (scanf("%d", &m) != 1) return 1;
  vector<int> keys;
  vector<int> par(n);
  for (int qi = 0; qi < m; ++qi) {
    int k;
    if (scanf("%d", &k) != 1) return 1;
    keys.resize(k);
    for (auto &v : keys) {
      if (scanf("%d", &v) != 1) return 1;
      --v;
    }
    long long best = LLONG_MAX;
    const int full = 1 << (n - 1);
    for (int mask = 0; mask < full; ++mask) {
      long long cost = 0;
      bool too_much = false;
      for (int i = 0; i < n - 1; ++i)
        if (mask >> i & 1) {
          cost += ew[i];
          if (cost >= best) too_much = true;
        }
      if (too_much) continue;
      // 切っていない辺だけで連結成分を作る。
      iota(par.begin(), par.end(), 0);
      auto find = [&](int x) {
        while (par[x] != x) x = par[x] = par[par[x]];
        return x;
      };
      for (int i = 0; i < n - 1; ++i)
        if (!(mask >> i & 1)) par[find(eu[i])] = find(ev[i]);
      bool ok = true;
      for (int v : keys)
        if (find(v) == find(0)) ok = false;
      if (ok) best = cost;
    }
    printf("%lld\n", best);
  }
  return 0;
}
