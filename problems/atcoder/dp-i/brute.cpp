// dp-i の愚直解。2^N 通りの表裏の並びを全部回して、表の個数が N/2 を超えるものの確率を足す。
// N <= 15 くらいの小さい入力でだけ使う。
#include <cstdio>
#include <vector>

int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  std::vector<long double> p(n);
  for (int i = 0; i < n; ++i) {
    double x;
    if (scanf("%lf", &x) != 1) return 1;
    p[i] = x;
  }
  long double ans = 0;
  for (int mask = 0; mask < (1 << n); ++mask) {
    if (__builtin_popcount(static_cast<unsigned>(mask)) <= n / 2) continue;
    long double prob = 1;
    for (int i = 0; i < n; ++i) prob *= ((mask >> i) & 1) ? p[i] : 1 - p[i];
    ans += prob;
  }
  printf("%.15Lf\n", ans);
}
