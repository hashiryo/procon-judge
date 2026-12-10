// atcoder-dwango2016qual-e の愚直解。位置 0 から L まで 1 つずつ「その位置に居るときの
// 最小コスト」を持ち、同じ時刻の花火をまとめて足してから、左からの最小 (歩いて前に進める)
// を取る DP。区分線形な凸関数の折れ点を扱わないので、PiecewiseLinearConvex とは別の
// 考え方になる。O(同時刻の組の数 × L) なので、L が小さいときだけ使う。
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

int main() {
  int n;
  long long l;
  if (scanf("%d %lld", &n, &l) != 2) return 1;
  std::vector<long long> t(n), p(n);
  for (int i = 0; i < n; ++i)
    if (scanf("%lld %lld", &t[i], &p[i]) != 2) return 1;
  const int L = static_cast<int>(l);
  const long long INF = 1LL << 62;
  std::vector<long long> dp(L + 1, 0), next(L + 1), add(L + 1);
  std::vector<int> cnt(L + 1);
  for (int i = 0; i < n;) {
    int j = i;
    while (j < n && t[j] == t[i]) ++j;
    // add[x] = sum_{k=i}^{j-1} |x - p[k]| を、x を 0 から L へ動かしながら求める。
    std::fill(cnt.begin(), cnt.end(), 0);
    long long cur = 0;
    for (int k = i; k < j; ++k) {
      ++cnt[static_cast<int>(p[k])];
      cur += p[k];
    }
    long long left = 0;
    for (int x = 0; x <= L; ++x) {
      if (x > 0) {
        left += cnt[x - 1];
        cur += left - ((j - i) - left);
      }
      add[x] = cur;
    }
    long long best = INF;
    for (int x = 0; x <= L; ++x) {
      best = std::min(best, dp[x]);
      next[x] = best + add[x];
    }
    dp.swap(next);
    i = j;
  }
  printf("%lld\n", *std::min_element(dp.begin(), dp.end()));
}
