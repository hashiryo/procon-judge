#include "pj.hpp"
// 愚直解: 値ごとの DP。
//   dp[v] = 直前までで x_{i-1} = v で終わる列の数
//   next[v] = [A_i <= v < B_i] * sum_{u <= v} dp[u]
// を i = 0..N-1 で回す O(NM)。N, M <= 131072 の大きいケースは 10 秒に
// 収まらず TLE になる。Library Checker の sol に naive が無いので、ここで書いた。
signed main() {
  FastScanner fs;
  const int n = fs.next_i32();
  const int width = fs.next_i32();
  vector<int> a(n), b(n);
  for (auto &x : a) x = fs.next_i32();
  for (auto &x : b) x = fs.next_i32();
  constexpr u32 mod = 998244353;

  vector<u32> dp(width, 0), ndp(width, 0), prefix(width + 1, 0);
  for (int v = a[0]; v < b[0]; ++v) dp[v] = 1;
  for (int i = 1; i < n; ++i) {
    // prefix[v + 1] = sum_{u <= v} dp[u]
    prefix[0] = 0;
    for (int v = 0; v < width; ++v) {
      u32 s = prefix[v] + dp[v];
      if (s >= mod) s -= mod;
      prefix[v + 1] = s;
    }
    for (int v = 0; v < width; ++v) ndp[v] = (a[i] <= v && v < b[i]) ? prefix[v + 1] : 0;
    dp.swap(ndp);
  }
  u32 ans = 0;
  for (int v = 0; v < width; ++v) {
    ans += dp[v];
    if (ans >= mod) ans -= mod;
  }
  printf("%u\n", ans);
}
