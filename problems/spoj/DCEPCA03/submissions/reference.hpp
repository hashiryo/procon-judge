#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。φ の線形篩を作り、累積和の 2 乗を返す。
// H = (Σ_{i<=N} φ(i))^2 で、N <= 10^4 なら 3×10^7 の 2 乗で 9×10^14 に収まる。
namespace spoj_dcepca03_internal {
using u64 = unsigned long long;

// φ(1) から φ(N) までの表。
inline std::vector<unsigned> totient_table_small(int N) {
  std::vector<unsigned> phi(N + 1), primes;
  std::vector<char> comp(N + 1, 0);
  if (N >= 1) phi[1] = 1;
  for (int i = 2; i <= N; ++i) {
    if (!comp[i]) primes.push_back((unsigned)i), phi[i] = (unsigned)i - 1;
    for (unsigned p : primes) {
      const long long v = (long long)i * (long long)p;
      if (v > N) break;
      comp[v] = 1;
      if (i % (int)p == 0) {
        phi[v] = phi[i] * p;
        break;
      }
      phi[v] = phi[i] * (p - 1);
    }
  }
  return phi;
}
}  // namespace spoj_dcepca03_internal

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using namespace spoj_dcepca03_internal;
  int N = 0;
  for (auto n : ns) N = std::max<int>(N, (int)n);
  const std::vector<unsigned> phi = totient_table_small(N);
  std::vector<u64> sum(N + 1, 0);
  for (int i = 1; i <= N; ++i) sum[i] = sum[i - 1] + (u64)phi[i];
  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) res.push_back(sum[n] * sum[n]);
  return res;
}
