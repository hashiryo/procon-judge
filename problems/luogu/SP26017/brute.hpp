#pragma once
#include <array>
#include <cstddef>
#include <vector>

// pj testdata crosscheck の愚直解。各問の長方形のすべての (i, j) で gcd(i, j) を取って足す。
// seed 1000 以上が出す n, m <= 60 の小さい入力だけで使う。
namespace luogu_sp26017_brute {
using u64 = unsigned long long;
constexpr u64 MOD = 1000000007;

inline u64 gcd_ull(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}
}  // namespace luogu_sp26017_brute

inline std::vector<unsigned long long> run(unsigned long long n, unsigned long long m,
                                           const std::vector<std::array<unsigned long long, 4>> &qs) {
  using namespace luogu_sp26017_brute;
  (void)n, (void)m;
  std::vector<u64> res;
  res.reserve(qs.size());
  for (const auto &q : qs) {
    u64 ans = 0;
    for (u64 i = q[0]; i <= q[2]; ++i)
      for (u64 j = q[1]; j <= q[3]; ++j) ans += gcd_ull(i, j);
    res.push_back(ans % MOD);
  }
  return res;
}
