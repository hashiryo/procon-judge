#pragma once
#include <vector>
// 比べ相手の素直な実装。五角数定理の漸化式
//   f(k) = Σ_{j >= 1} (-1)^{j-1} (f(k - j(3j-1)/2) + f(k - j(3j+1)/2))
// をそのまま回す O(n sqrt n)。n = 10^5 で 4.5*10^7 回ほどで、NTT の O(n log n) より遅い。
inline std::vector<unsigned long long> run(int n) {
  constexpr long long MOD = 998244353;
  std::vector<long long> f(n + 1);
  f[0] = 1;
  for (int k = 1; k <= n; ++k) {
    long long s = 0;
    for (int j = 1;; ++j) {
      const long long a = (long long)j * (3 * j - 1) / 2;
      if (a > k) break;
      const long long sign = (j & 1) ? 1 : -1;
      s += sign * f[k - a];
      const long long b = (long long)j * (3 * j + 1) / 2;
      if (b <= k) s += sign * f[k - b];
    }
    s %= MOD;
    if (s < 0) s += MOD;
    f[k] = s;
  }
  std::vector<unsigned long long> r(n);
  for (int i = 1; i <= n; ++i) r[i - 1] = (unsigned long long)f[i];
  return r;
}
