#pragma once
#include <cstddef>
#include <vector>

// pj testdata crosscheck の愚直解。各 x について 1 から √x まで割り、割り切れる d を数える。
// 参照実装 (倍数への足し上げ) とは別の求め方で、seed 1000 以上が出す x <= 10^4 の入力だけで使う。
namespace cses1713_brute {
inline unsigned divisor_count(unsigned x) {
  unsigned c = 0;
  for (unsigned long long d = 1; d * d <= x; ++d)
    if (x % d == 0) c += (d * d == x ? 1u : 2u);
  return c;
}
}  // namespace cses1713_brute

inline std::vector<unsigned> run(const std::vector<unsigned> &xs) {
  using namespace cses1713_brute;
  std::vector<unsigned> res;
  res.reserve(xs.size());
  for (auto x : xs) res.push_back(divisor_count(x));
  return res;
}
