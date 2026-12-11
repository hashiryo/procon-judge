#pragma once
#include <vector>

// pj testdata crosscheck の愚直解。各問で 1 <= x <= N、1 <= y <= M のすべての組の gcd を取り、
// 素数かを確かめる。seed 1000 以上が出す N, M <= 60 の小さい入力だけで使う。
namespace luogu_p2257_brute {
using u64 = unsigned long long;

inline bool is_prime(u64 n) {
  if (n < 2) return false;
  for (u64 d = 2; d * d <= n; ++d)
    if (n % d == 0) return false;
  return true;
}

inline u64 gcd_ull(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}
}  // namespace luogu_p2257_brute

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns,
                                           const std::vector<unsigned long long> &ms) {
  using namespace luogu_p2257_brute;
  std::vector<u64> res(ns.size());
  for (std::size_t t = 0; t < ns.size(); ++t) {
    u64 ans = 0;
    for (u64 x = 1; x <= ns[t]; ++x)
      for (u64 y = 1; y <= ms[t]; ++y)
        if (is_prime(gcd_ull(x, y))) ++ans;
    res[t] = ans;
  }
  return res;
}
