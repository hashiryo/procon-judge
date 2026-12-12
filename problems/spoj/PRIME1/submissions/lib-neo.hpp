#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/enumerate_primes.hpp"

// NeoLibrary の enumerate_primes で √(最大の n) 以下の素数を作り (30 の車輪のビットの篩)、
// 各組の [m, n] の区間篩は提出の中で書く (NeoLibrary に区間 [m, n] を篩う口がまだ無い)。
namespace spoj_prime1_lib {
using u64 = unsigned long long;

inline unsigned isqrt(unsigned n) {
  u64 r = (u64)std::sqrt((double)n);
  while (r * r > n) --r;
  while ((r + 1) * (r + 1) <= n) ++r;
  return (unsigned)r;
}
}  // namespace spoj_prime1_lib

inline std::vector<std::vector<unsigned>> run(const std::vector<std::array<unsigned, 2>> &qs) {
  using namespace spoj_prime1_lib;
  unsigned mx = 1;
  for (const auto &q : qs) mx = std::max(mx, q[1]);
  const std::vector<unsigned> base = enumerate_primes(isqrt(mx));

  std::vector<std::vector<unsigned>> res;
  res.reserve(qs.size());
  for (const auto &q : qs) {
    std::vector<unsigned> ps;
    const unsigned m = q[0], n = q[1];
    const unsigned lo = m < 2 ? 2 : m;
    if (lo > n) {
      res.push_back(std::move(ps));
      continue;
    }
    std::vector<bool> composite((std::size_t)(n - lo) + 1, false);
    for (unsigned p : base) {
      if ((u64)p * p > n) break;
      const u64 first = ((u64)lo + p - 1) / p * p;
      for (u64 x = std::max<u64>((u64)p * p, first); x <= n; x += p)
        composite[(std::size_t)(x - lo)] = true;
    }
    ps.reserve((std::size_t)(n - lo) / 8 + 8);
    for (unsigned x = lo; x <= n; ++x)
      if (!composite[x - lo]) ps.push_back(x);
    res.push_back(std::move(ps));
  }
  return res;
}
