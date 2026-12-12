#pragma once
#include <algorithm>
#include <vector>

// 期待出力を作る参照実装 (ライブラリを読まない)。メビウス関数を線形篩で作り、互いに素な組の
// 個数を Σ μ(d) (⌊R/d⌋ - ⌊(L-1)/d⌋)^2 で出す。G = 範囲の全組 - 互いに素な組、
// S = x | y で x < y、x >= 2 の組 (倍数を 1 つずつ数える)、D = x = y >= 2 の組とすると、
// 答えは G - 2S - D。
namespace atcoder_abc206_e_reference {
inline std::vector<int> mobius(int n) {
  std::vector<int> mu(n + 1), primes;
  std::vector<char> comp(n + 1);
  mu[1] = 1;
  for (int i = 2; i <= n; ++i) {
    if (!comp[i]) primes.push_back(i), mu[i] = -1;
    for (int p : primes) {
      if ((long long)i * p > n) break;
      comp[i * p] = 1;
      if (i % p == 0) {
        mu[i * p] = 0;
        break;
      }
      mu[i * p] = -mu[i];
    }
  }
  return mu;
}
}  // namespace atcoder_abc206_e_reference

inline unsigned long long run(int l, int r) {
  using namespace atcoder_abc206_e_reference;
  const std::vector<int> mu = mobius(r);
  long long coprime = 0;
  for (int d = 1; d <= r; ++d) {
    if (!mu[d]) continue;
    const long long c = r / d - (l - 1) / d;
    coprime += (long long)mu[d] * c * c;
  }
  const long long total = (long long)(r - l + 1) * (r - l + 1);
  const long long g = total - coprime;
  long long s = 0;
  for (int x = std::max(l, 2); x <= r; ++x)
    for (int y = 2 * x; y <= r; y += x)
      if (y >= l) ++s;
  const long long d = std::max(0, r - std::max(l, 2) + 1);
  return (unsigned long long)(g - 2 * s - d);
}
