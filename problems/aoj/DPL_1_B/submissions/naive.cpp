// 素直な 0-1 ナップサックの DP (ライブラリを使わない)。重さ j 以下で得られる価値の最大を、品物ごとに後ろから更新する。
#include <algorithm>
#include <cstdio>
#include <vector>
int main() {
  int n, w;
  if (scanf("%d %d", &n, &w) != 2) return 1;
  std::vector<int> v(n), wt(n);
  for (int i = 0; i < n; ++i)
    if (scanf("%d %d", &v[i], &wt[i]) != 2) return 1;
  std::vector<long long> dp(w + 1, 0);
  for (int i = 0; i < n; ++i)
    for (int j = w; j >= wt[i]; --j) dp[j] = std::max(dp[j], dp[j - wt[i]] + v[i]);
  printf("%lld\n", dp[w]);
}
