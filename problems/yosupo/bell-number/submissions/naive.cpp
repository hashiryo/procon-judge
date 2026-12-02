#include "pj.hpp"
// 愚直解: ベル数の指数型母関数 B(x) = exp(e^x - 1) を微分して得る
//   g' = e^x g,  g_n = (1/n) Σ_{k=0}^{n-1} g_k/(n-1-k)!   (g_n = B_n/n!)
// をそのまま回す O(N^2)。Library Checker の sol に naive が無いので、ここで書いた。
// NTT も fps の exp も使わない、いちばん短い式のままにしてある。
// N = 500000 では回り切らない (100000 以上が TLE になる見込み)。
#include <memory>

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  constexpr u32 mod = 998244353;

  vector<u32> inv(n + 1, 1), invfact(n + 1, 1);
  for (int i = 2; i <= n; ++i) inv[i] = (u32)((u64)(mod - mod / i) * inv[mod % i] % mod);
  for (int i = 1; i <= n; ++i) invfact[i] = (u32)((u64)invfact[i - 1] * inv[i] % mod);

  // g は B_n/n! を、fact は n! を持つ。
  vector<u32> g(n + 1), fact(n + 1);
  g[0] = fact[0] = 1;
  for (int i = 1; i <= n; ++i) fact[i] = (u32)((u64)fact[i - 1] * i % mod);
  for (int i = 1; i <= n; ++i) {
    // 各項は mod^2 未満、n 項の和でも 2^80 未満なので __int128 で溜めて最後に 1 回割る。
    unsigned __int128 acc = 0;
    for (int k = 0; k < i; ++k) acc += (u64)g[k] * invfact[i - 1 - k];
    g[i] = (u32)((u64)(u32)(acc % mod) * inv[i] % mod);
  }

  vector<u32> ans(n + 1);
  for (int i = 0; i <= n; ++i) ans[i] = (u32)((u64)g[i] * fact[i] % mod);
  print_all(ans, ' ');
}
