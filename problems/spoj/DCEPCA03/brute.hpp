#pragma once
#include <vector>

// pj testdata crosscheck の愚直解。各 i の φ を試し割りで 1 つずつ出して足し、
// その 2 乗を返す。参照実装 (篩) とは別の求め方で、seed 1000 以上が出す
// N <= 300 の小さい入力だけで使う。
namespace spoj_dcepca03_brute {
using u64 = unsigned long long;

inline u64 phi_by_trial(u64 n) {
  u64 r = n, x = n;
  for (u64 p = 2; p * p <= x; ++p) {
    if (x % p) continue;
    while (x % p == 0) x /= p;
    r -= r / p;
  }
  if (x > 1) r -= r / x;
  return r;
}
}  // namespace spoj_dcepca03_brute

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using namespace spoj_dcepca03_brute;
  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) {
    u64 s = 0;
    for (u64 i = 1; i <= n; ++i) s += phi_by_trial(i);
    res.push_back(s * s);
  }
  return res;
}
