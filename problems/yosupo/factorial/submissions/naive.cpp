#include "pj.hpp"
// 愚直解: N! を 1 から N まで掛ける。N >= MOD/2 のときは (MOD-1)! ≡ -1 (mod MOD) を
// 使って N+1 から MOD-1 までを掛け、その逆数を取る。O(min(N, MOD-N))。
// Library Checker の sol の naive.cpp (enumerative_combinatorics/factorial) の写し。
// 変えた所: 入出力を must_scan にした。大きい N は 10 秒に収まらず TLE する。
constexpr int mod = 998244353;

void solve() {
  int N;
  must_scan(scanf("%d", &N), 1);
  if (N < mod / 2) {
    long long x = 1;
    for (int n = 1; n <= N; ++n) x = x * n % mod;
    printf("%lld\n", x);
  } else {
    long long x = mod - 1;  // (mod-1)!
    long long y = 1;
    for (int n = N + 1; n <= mod - 1; ++n) {
      y = y * n % mod;
    }
    // x / y = x * y^(mod-2)
    long long n = mod - 2;
    while (n) {
      if (n & 1) x = x * y % mod;
      y = y * y % mod;
      n /= 2;
    }
    printf("%lld\n", x);
  }
}

signed main() {
  int T;
  must_scan(scanf("%d", &T), 1);
  for (int t = 0; t < T; ++t) solve();
  return 0;
}
