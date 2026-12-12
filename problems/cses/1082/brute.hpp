#pragma once
#include <vector>

// pj testdata crosscheck の愚直解。σ(i) の篩 (各 d を倍数へ足す) で i = 1..n の σ を作り、
// 足して 10^9+7 で割った余りを出す。seed 1000 以上が出す、n <= 2×10^5 の小さい入力だけで使う。
namespace cses1082_brute {
using u64 = unsigned long long;
constexpr u64 MOD = 1000000007;
}  // namespace cses1082_brute

inline unsigned long long run(unsigned long long n) {
  using namespace cses1082_brute;
  std::vector<u64> s(n + 1, 0);
  for (u64 d = 1; d <= n; ++d)
    for (u64 k = d; k <= n; k += d) s[k] += d;
  u64 ans = 0;
  for (u64 i = 1; i <= n; ++i) ans = (ans + s[i] % MOD) % MOD;
  return ans;
}
