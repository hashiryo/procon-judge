#pragma once
#include <vector>
// NeoLibrary の is_prime (Baillie-PSW) を呼ぶ。10^5 個の 10^18 までの数で、素数判定の
// 重い入力を測る。
#include "neo/base/core/nt/is_prime.hpp"

inline std::vector<unsigned long long> run(const std::vector<unsigned long long>& xs) {
  std::vector<unsigned long long> r;
  r.reserve(xs.size());
  for (auto x : xs) r.push_back(is_prime(x) ? 1 : 0);
  return r;
}
