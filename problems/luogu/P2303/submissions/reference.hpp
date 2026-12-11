#pragma once
#include <cstddef>
#include <utility>
#include <vector>

// 期待出力を作る参照実装。n を試し割りで素因数分解し、約数 d をすべて作って
// Σ_{d | n} φ(d) (n / d) を足す。gcd(i, n) = d の i は φ(n / d) 個なので、
// Σ_{i=1}^{n} gcd(i, n) = Σ_{d | n} d φ(n / d) = Σ_{d | n} φ(d) (n / d)。
namespace luogu_p2303_internal {
using u64 = unsigned long long;

inline std::vector<std::pair<u64, int>> factorize_trial(u64 n) {
  std::vector<std::pair<u64, int>> f;
  for (u64 p = 2; p * p <= n; p += (p == 2 ? 1 : 2)) {
    if (n % p) continue;
    int e = 0;
    while (n % p == 0) n /= p, ++e;
    f.emplace_back(p, e);
  }
  if (n > 1) f.emplace_back(n, 1);
  return f;
}

// 約数 d ごとの φ(d) と、φ(d) (n / d) の和。素数べきの分を再帰で掛けていく。
inline u64 sum_over_divisors(const std::vector<std::pair<u64, int>> &f, std::size_t i, u64 n, u64 d,
                             u64 phi) {
  if (i == f.size()) return phi * (n / d);
  const u64 p = f[i].first;
  const int e = f[i].second;
  u64 ans = 0, pe = 1, ph = 1;
  for (int k = 0; k <= e; ++k) {
    ans += sum_over_divisors(f, i + 1, n, d * pe, phi * ph);
    pe *= p;
    ph = (k == 0) ? p - 1 : ph * p;
  }
  return ans;
}
}  // namespace luogu_p2303_internal

inline unsigned long long run(unsigned long long n) {
  using namespace luogu_p2303_internal;
  return sum_over_divisors(factorize_trial(n), 0, n, 1, 1);
}
