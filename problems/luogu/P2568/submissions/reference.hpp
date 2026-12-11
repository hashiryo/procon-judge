#pragma once
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。線形篩で φ の表を作り、その累積和と、φ(p) = p - 1 になる p が
// 素数であることを使う。
// gcd(x, y) = p (素数) の組は、x = p a、y = p b、gcd(a, b) = 1、a, b <= n / p と書けて、
// その数は 2 Σ_{i <= n/p} φ(i) - 1 になる。n <= 10^7 で答えは 1.4×10^13 ほど。
namespace luogu_p2568_internal {
using u64 = unsigned long long;

// φ(1) から φ(N) までの表。
inline std::vector<int> totient_table_int(int N) {
  std::vector<int> phi(N + 1), primes;
  std::vector<char> comp(N + 1, 0);
  if (N >= 1) phi[1] = 1;
  for (int i = 2; i <= N; ++i) {
    if (!comp[i]) primes.push_back(i), phi[i] = i - 1;
    for (int p : primes) {
      const long long v = (long long)i * p;
      if (v > N) break;
      comp[v] = 1;
      if (i % p == 0) {
        phi[v] = phi[i] * p;
        break;
      }
      phi[v] = phi[i] * (p - 1);
    }
  }
  return phi;
}
}  // namespace luogu_p2568_internal

inline unsigned long long run(unsigned long long n) {
  using namespace luogu_p2568_internal;
  const int N = (int)n;
  const std::vector<int> phi = totient_table_int(N);
  std::vector<u64> sum(N + 1);
  for (int i = 1; i <= N; ++i) sum[i] = sum[i - 1] + (u64)phi[i];
  u64 ans = 0;
  for (int p = 2; p <= N; ++p)
    if (phi[p] == p - 1) ans += 2 * sum[N / p] - 1;
  return ans;
}
