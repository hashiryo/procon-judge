#pragma once

// pj testdata crosscheck の愚直解。(n mod i)(m mod j) を i != j のすべての組で足し、
// 19940417 で割った余りを出す。seed 1000 以上が出す、n, m <= 60 の小さい入力だけで使う。
namespace luogu_p2260_brute {
using u64 = unsigned long long;
constexpr u64 MOD = 19940417;
}  // namespace luogu_p2260_brute

inline unsigned long long run(unsigned long long n, unsigned long long m) {
  using namespace luogu_p2260_brute;
  u64 ans = 0;
  for (u64 i = 1; i <= n; ++i) {
    const u64 a = n % i;
    for (u64 j = 1; j <= m; ++j) {
      if (i == j) continue;
      ans = (ans + a * (m % j)) % MOD;
    }
  }
  return ans;
}
