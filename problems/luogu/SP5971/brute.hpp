#pragma once
#include <cstddef>
#include <vector>

// pj testdata crosscheck の愚直解。各 n で i = 1..n の lcm(i, n) = i n / gcd(i, n) を足す。
// seed 1000 以上が出す n <= 2000 の小さい入力だけで使う。
namespace luogu_sp5971_brute {
using u64 = unsigned long long;

inline u64 gcd_ull(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}
}  // namespace luogu_sp5971_brute

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using namespace luogu_sp5971_brute;
  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) {
    u64 ans = 0;
    for (u64 i = 1; i <= n; ++i) ans += i / gcd_ull(i, n) * n;
    res.push_back(ans);
  }
  return res;
}
