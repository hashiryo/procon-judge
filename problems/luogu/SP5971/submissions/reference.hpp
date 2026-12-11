#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。φ の線形篩を作り、G(n) = Σ_{d | n} d φ(d) を約数の篩で埋める。
// Σ_{i=1}^{n} lcm(i, n) = n (G(n) + 1) / 2。
// lcm(i, n) = i n / gcd(i, n) で、g = gcd(i, n)、i = g t、m = n / g と置くと、
// Σ_{i=1}^{n} lcm(i, n) = n Σ_{m | n} Σ_{t <= m, gcd(t, m) = 1} t。
// Σ_{t <= m, gcd(t, m) = 1} t は m >= 2 で m φ(m) / 2、m = 1 で 1 なので、
// これは n (1 + Σ_{m | n, m >= 2} m φ(m) / 2) = n (G(n) + 1) / 2 になる。
namespace luogu_sp5971_internal {
using u64 = unsigned long long;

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
}  // namespace luogu_sp5971_internal

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using namespace luogu_sp5971_internal;
  u64 N = 1;
  for (auto n : ns) N = std::max(N, n);
  const std::vector<int> phi = totient_table_int((int)N);
  std::vector<u64> g(N + 1, 0);
  for (u64 d = 1; d <= N; ++d) {
    const u64 v = d * (u64)phi[d];
    for (u64 m = d; m <= N; m += d) g[m] += v;
  }
  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) res.push_back(n * (g[n] + 1) / 2);
  return res;
}
