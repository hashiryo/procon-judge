#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。φ の線形篩で φ の表とその累積和を作る。
// Σ_{1 <= i, j <= N} gcd(i, j) = Σ_{d <= N} φ(d) ⌊N/d⌋^2 で、Σ_{i < j} = (この和 - N(N+1)/2) / 2。
// 各問は ⌊N/d⌋ が変わらない区間ごとにまとめる。
namespace luogu_sp3871_internal {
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

inline u64 answer(u64 n, const std::vector<u64> &sum) {
  u64 f = 0;
  for (u64 l = 1, r; l <= n; l = r + 1) {
    const u64 q = n / l;
    r = n / q;
    f += (sum[r] - sum[l - 1]) * q * q;
  }
  return (f - n * (n + 1) / 2) / 2;
}
}  // namespace luogu_sp3871_internal

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using namespace luogu_sp3871_internal;
  u64 N = 1;
  for (auto n : ns) N = std::max(N, n);
  const std::vector<int> phi = totient_table_int((int)N);
  std::vector<u64> sum(N + 1);
  for (u64 i = 1; i <= N; ++i) sum[i] = sum[i - 1] + (u64)phi[i];
  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) res.push_back(answer(n, sum));
  return res;
}
