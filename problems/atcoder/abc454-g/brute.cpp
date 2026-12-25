// abc454-g の愚直解。親と色を擬似コードで復元し、頂点ごとに部分木の頂点を全部たどって色の個数を数え、
// 最大値 m と最大値を持つ色の数 k を求める。O(N^2) なので小さい入力でだけ使う。
#include <algorithm>
#include <cstdio>
#include <vector>

int main() {
  constexpr long long MOD = 998244353;
  constexpr long long MASK31 = (1LL << 31) - 1;
  int n, m, f;
  long long seed;
  if (scanf("%d %lld %d %d", &n, &seed, &m, &f) != 4) return 1;
  std::vector<int> q(m + 1, 0), d(m + 1, 0);
  for (int i = 2; i <= m; ++i)
    if (scanf("%d", &q[i]) != 1) return 1;
  for (int i = 1; i <= m; ++i)
    if (scanf("%d", &d[i]) != 1) return 1;
  std::vector<int> par(n, -1), color(n, 0);
  std::vector<std::vector<int>> child(n);
  long long state = seed;
  for (int i = 2; i <= n; ++i) {
    const int pi = i <= m ? q[i] : int(state % (i - 1)) + 1;
    par[i - 1] = pi - 1;
    child[pi - 1].push_back(i - 1);
    state = (state * 1103515245LL + 12345) & MASK31;
  }
  for (int i = 1; i <= n; ++i) {
    color[i - 1] = i <= m ? d[i] : int(state % f) + 1;
    state = (state * 1103515245LL + 12345) & MASK31;
  }
  long long ans = 0;
  std::vector<int> cnt(n + 1), stack;
  for (int v = 0; v < n; ++v) {
    std::fill(cnt.begin(), cnt.end(), 0);
    stack.assign(1, v);
    while (!stack.empty()) {
      const int u = stack.back();
      stack.pop_back();
      ++cnt[color[u]];
      for (const int w : child[u]) stack.push_back(w);
    }
    int mx = 0;
    for (int c = 1; c <= n; ++c) mx = std::max(mx, cnt[c]);
    int k = 0;
    for (int c = 1; c <= n; ++c)
      if (cnt[c] == mx) ++k;
    const long long i = v + 1;
    ans = (ans + (long long)(mx ^ int(i)) * (k ^ int(i))) % MOD;
  }
  printf("%lld\n", ans);
}
