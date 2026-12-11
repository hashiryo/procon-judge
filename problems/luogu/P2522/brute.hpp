#pragma once
#include <array>
#include <vector>

// pj testdata crosscheck の愚直解。各問で [a, b] と [c, d] のすべての組の gcd を取り、k と比べる。
// seed 1000 以上が出す、範囲が 60 以下の小さい入力だけで使う。
namespace luogu_p2522_brute {
using u64 = unsigned long long;

inline u64 gcd_ull(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}
}  // namespace luogu_p2522_brute

inline std::vector<unsigned long long> run(
    const std::vector<std::array<unsigned long long, 5>> &qs) {
  using namespace luogu_p2522_brute;
  std::vector<u64> res;
  res.reserve(qs.size());
  for (const auto &q : qs) {
    const u64 a = q[0], b = q[1], c = q[2], d = q[3], k = q[4];
    u64 ans = 0;
    for (u64 x = a; x <= b; ++x)
      for (u64 y = c; y <= d; ++y)
        if (gcd_ull(x, y) == k) ++ans;
    res.push_back(ans);
  }
  return res;
}
