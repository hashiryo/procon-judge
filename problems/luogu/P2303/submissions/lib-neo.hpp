#pragma once
#include <cstddef>
#include <utility>
#include <vector>

#include "neo/algo/compute/nt/factorize.hpp"

// NeoLibrary の factorize_pairs で素因数分解し、約数 d をすべて作って Σ_{d | n} φ(d) (n / d) を足す。
// gcd(i, n) = d の i は φ(n / d) 個なので、Σ_{i=1}^{n} gcd(i, n) = Σ_{d | n} φ(d) (n / d)。
namespace luogu_p2303_lib {
using u64 = unsigned long long;

// 素数べきの分を再帰で掛けていく。phi は今の約数 d の φ(d)。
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
}  // namespace luogu_p2303_lib

inline unsigned long long run(unsigned long long n) {
  using namespace luogu_p2303_lib;
  return sum_over_divisors(factorize_pairs(n), 0, n, 1, 1);
}
