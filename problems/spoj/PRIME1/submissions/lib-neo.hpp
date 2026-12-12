#pragma once
#include <array>
#include <vector>

#include "neo/base/core/nt/range_primes.hpp"

// NeoLibrary の enumerate_primes_between (区間篩) で、各組の [m, n] の素数を昇順に作る。
// 基底の素数は √n までで足り、区間の幅は 10^5 以下。
inline std::vector<std::vector<unsigned>> run(const std::vector<std::array<unsigned, 2>> &qs) {
  std::vector<std::vector<unsigned>> res;
  res.reserve(qs.size());
  for (const auto &q : qs) {
    const std::vector<unsigned long long> ps = enumerate_primes_between(q[0], q[1]);
    res.emplace_back(ps.begin(), ps.end());
  }
  return res;
}
