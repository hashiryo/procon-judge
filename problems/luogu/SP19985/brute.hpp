#pragma once
#include <vector>

// pj testdata crosscheck の愚直解。1 <= i < j <= N のすべての組の gcd を足す。
// 64 bit の和は自然に 2^64 で回るので、そのまま答えの余りになる。
// seed 1000 以上が出す N <= 60 の小さい入力だけで使う。
namespace luogu_sp19985_brute {
using u64 = unsigned long long;

inline u64 gcd_u64(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}
}  // namespace luogu_sp19985_brute

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using namespace luogu_sp19985_brute;
  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) {
    u64 g = 0;
    for (u64 i = 1; i < n; ++i)
      for (u64 j = i + 1; j <= n; ++j) g += gcd_u64(i, j);
    res.push_back(g);
  }
  return res;
}
