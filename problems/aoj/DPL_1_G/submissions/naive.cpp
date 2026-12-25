// 素直な個数制限つきナップサック (ライブラリを使わない)。品物 i を 1、2、4、... 個の束に分けて 0-1 ナップサックの
// 品物に直し、重さの上限 W の DP を回す。O(W Σ log m_i)。
#include <algorithm>
#include <cstdio>
#include <vector>
int main() {
  int n, w;
  if (scanf("%d %d", &n, &w) != 2) return 1;
  std::vector<long long> dp(w + 1, 0);
  for (int i = 0; i < n; ++i) {
    int v, wt, m;
    if (scanf("%d %d %d", &v, &wt, &m) != 3) return 1;
    for (int k = 1; m > 0; k *= 2) {
      const int take = std::min(k, m);
      m -= take;
      const int ww = wt * take;
      if (ww > w) continue;
      const long long vv = 1LL * v * take;
      for (int j = w; j >= ww; --j) dp[j] = std::max(dp[j], dp[j - ww] + vv);
    }
  }
  printf("%lld\n", dp[w]);
}
