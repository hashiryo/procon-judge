// codechef-CCDSAP の愚直解。受験者を席の順に並べ、何番目まで置いたかを状態にして、
// 最後に置いた席から 2 以上右の席へ置く DP。PiecewiseLinearConvex を使わないので別の考え方。
// O(N × 受験者の数) なので、N が小さいときだけ使う。
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

int main() {
  int t;
  if (scanf("%d", &t) != 1) return 1;
  while (t--) {
    int n;
    if (scanf("%d", &n) != 1) return 1;
    static char buf[200001];
    if (scanf("%200000s", buf) != 1) return 1;
    std::string s(buf);
    std::vector<int> pos;
    for (int i = 0; i < n; ++i)
      if (s[i] == '1') pos.push_back(i);
    const int k = static_cast<int>(pos.size());
    const long long INF = 1LL << 60;
    if (k == 0) {
      printf("0\n");
      continue;
    }
    if (k > (n + 1) / 2) {
      printf("impossible\n");
      continue;
    }
    std::vector<long long> dp(n, INF), next(n, INF);
    for (int p = 0; p < n; ++p) dp[p] = std::llabs(static_cast<long long>(p) - pos[0]);
    for (int j = 1; j < k; ++j) {
      std::fill(next.begin(), next.end(), INF);
      long long best = INF;
      for (int p = 0; p < n; ++p) {
        const int q = p - 2;
        if (q >= 0) best = std::min(best, dp[q]);
        if (best != INF) next[p] = best + std::llabs(static_cast<long long>(p) - pos[j]);
      }
      dp.swap(next);
    }
    long long ans = INF;
    for (int p = 0; p < n; ++p) ans = std::min(ans, dp[p]);
    printf("%lld\n", ans);
  }
}
