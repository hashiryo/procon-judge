#pragma once
#include <array>
#include <cstddef>
#include <vector>

// pj testdata crosscheck の愚直解。各組の [m, n] の数を 1 つずつ、2 から √x までの
// すべての整数で割って素数かを確かめる。参照実装 (区間篩) とは別の求め方で、
// seed 1000 以上が出す n <= 10^5、幅 <= 2000 の入力だけで使う。
namespace spoj_prime1_brute {
using u64 = unsigned long long;

inline bool is_prime(unsigned x) {
  if (x < 2) return false;
  for (u64 d = 2; d * d <= x; ++d)
    if (x % d == 0) return false;
  return true;
}
}  // namespace spoj_prime1_brute

inline std::vector<std::vector<unsigned>> run(const std::vector<std::array<unsigned, 2>> &qs) {
  using namespace spoj_prime1_brute;
  std::vector<std::vector<unsigned>> res;
  res.reserve(qs.size());
  for (const auto &q : qs) {
    std::vector<unsigned> ps;
    for (unsigned x = q[0]; x <= q[1] && x >= q[0]; ++x)
      if (is_prime(x)) ps.push_back(x);
    res.push_back(std::move(ps));
  }
  return res;
}
