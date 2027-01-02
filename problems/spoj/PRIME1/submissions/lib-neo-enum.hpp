#pragma once
// NeoLibrary の enumerate_primes (neo/base/core/nt/enumerate_primes.hpp) を各組の上限 n まで使い、
// m <= p <= n の素数を返す。区間だけを篩う range_primes と比べるため。
#include <algorithm>
#include <array>
#include <vector>

#include "neo/base/core/nt/enumerate_primes.hpp"

inline std::vector<std::vector<unsigned>> run(const std::vector<std::array<unsigned, 2>> &qs) {
  std::vector<std::vector<unsigned>> res;
  res.reserve(qs.size());
  for (const auto &q : qs) {
    const std::vector<unsigned> ps = enumerate_primes(q[1]);
    res.emplace_back(ps.begin() + (std::lower_bound(ps.begin(), ps.end(), q[0]) - ps.begin()), ps.end());
  }
  return res;
}
