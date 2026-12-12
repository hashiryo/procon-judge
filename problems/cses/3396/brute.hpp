#pragma once
#include <cstddef>
#include <vector>

// pj testdata crosscheck の愚直解。n + 1 から順に、2 から √x までのすべての整数で
// 割って素数かを確かめる。参照実装 (10^6 までの素数の試し割り) とは別の書き方で、
// seed 1000 以上が出す n <= 10^6 の入力だけで使う。
namespace cses3396_brute {
using u64 = unsigned long long;

inline bool is_prime(u64 x) {
  if (x < 2) return false;
  for (u64 d = 2; d * d <= x; ++d)
    if (x % d == 0) return false;
  return true;
}
}  // namespace cses3396_brute

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using namespace cses3396_brute;
  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) {
    for (u64 x = n + 1;; ++x)
      if (is_prime(x)) {
        res.push_back(x);
        break;
      }
  }
  return res;
}
