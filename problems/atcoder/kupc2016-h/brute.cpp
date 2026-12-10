// atcoder-kupc2016-h の愚直解。位置 i と i+1 の間を流れる量 c を状態にした DP。
// 位置 i で「左から来た量 + A_i - B_i - 右へ出す量」が余り (捨てる分) で、これが 0 以上なら
// 成り立つ。コストは各辺の |c| の和。区分線形な凸関数の折れ点を扱わないので、
// PiecewiseLinearConvex とは別の考え方になる。O(N × A の和) なので、和が小さいときだけ使う。
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  std::vector<long long> a(n), b(n);
  for (auto& x : a)
    if (scanf("%lld", &x) != 1) return 1;
  for (auto& x : b)
    if (scanf("%lld", &x) != 1) return 1;
  long long s = 0;
  for (auto x : a) s += x;
  const int R = static_cast<int>(s);
  const long long INF = 1LL << 62;
  // dp[c + R]: 辺 i を右向きに c だけ流したときの、ここまでのコストの最小。
  std::vector<long long> dp(2 * R + 1, INF), next(2 * R + 1), suf(2 * R + 2, INF);
  dp[R] = 0;
  for (int i = 0; i + 1 < n; ++i) {
    // 位置 i の処理。c_i <= A_i + c_{i-1} - B_i で、c_i のコストは |c_i|。
    suf[2 * R + 1] = INF;
    for (int k = 2 * R; k >= 0; --k) suf[k] = std::min(suf[k + 1], dp[k]);
    std::fill(next.begin(), next.end(), INF);
    for (int c = -R; c <= R; ++c) {
      long long need = static_cast<long long>(c) + b[i] - a[i];
      if (need > R) continue;
      int idx = need <= -R ? 0 : static_cast<int>(need) + R;
      if (suf[idx] == INF) continue;
      next[c + R] = suf[idx] + std::llabs(c);
    }
    dp.swap(next);
  }
  // 最後の位置 N では、A_N + c - B_N >= 0 ならよい。
  long long need = b[n - 1] - a[n - 1];
  int idx = need <= -R ? 0 : need >= R ? 2 * R : static_cast<int>(need) + R;
  long long ans = INF;
  for (int k = idx; k <= 2 * R; ++k) ans = std::min(ans, dp[k]);
  printf("%lld\n", ans);
}
