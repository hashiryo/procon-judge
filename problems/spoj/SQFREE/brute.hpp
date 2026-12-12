#pragma once
#include <vector>

// pj testdata crosscheck の愚直解。n までの表を作り、p^2 の倍数を落として数える。
// 参照実装 (μ と商の区間) とは別の求め方で、seed 1000 以上が出す n <= 10^6 の
// 小さい入力だけで使う。
namespace spoj_sqfree_brute {
using u64 = unsigned long long;

inline u64 count(u64 n) {
  if (!n) return 0;
  std::vector<char> sqfree(n + 1, 1);
  for (u64 p = 2; p * p <= n; ++p)
    for (u64 m = p * p; m <= n; m += p * p) sqfree[m] = 0;
  u64 c = 0;
  for (u64 i = 1; i <= n; ++i) c += sqfree[i];
  return c;
}
}  // namespace spoj_sqfree_brute

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using namespace spoj_sqfree_brute;
  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) res.push_back(count(n));
  return res;
}
