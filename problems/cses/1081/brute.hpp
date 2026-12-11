#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

// pj testdata crosscheck の愚直解。i < j のすべての組の gcd を取り、最大を返す O(n^2 log A)。
// seed 1000 以上が出す n <= 120 の入力だけで使う。
namespace cses1081_brute {
using u64 = unsigned long long;

inline unsigned gcd_u32(unsigned a, unsigned b) {
  while (b) {
    const unsigned t = a % b;
    a = b, b = t;
  }
  return a;
}
}  // namespace cses1081_brute

inline unsigned long long run(const std::vector<unsigned int> &a) {
  using namespace cses1081_brute;
  unsigned best = 1;
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = i + 1; j < a.size(); ++j) best = std::max(best, gcd_u32(a[i], a[j]));
  return best;
}
