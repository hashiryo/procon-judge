#pragma once
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/is_prime.hpp"

// NeoLibrary の is_prime (Baillie-PSW) で、n + 1 から順に素数を探す。
// 10^12 付近の素数の間隔は平均 27.6 ほどなので、1 問あたり数十回の判定で済む。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  std::vector<unsigned long long> res;
  res.reserve(ns.size());
  for (auto n : ns) {
    for (unsigned long long x = n + 1;; ++x)
      if (is_prime(x)) {
        res.push_back(x);
        break;
      }
  }
  return res;
}
