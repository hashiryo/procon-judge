#pragma once
#include <algorithm>
#include <vector>
// NeoLibrary の enumerate_primes で n の最大まで篩い、各 n は素数との二分探索で数える。
#include "neo/base/core/nt/enumerate_primes.hpp"

inline std::vector<unsigned long long> run(const std::vector<unsigned long long>& ns) {
  unsigned mx = 0;
  for (unsigned long long n : ns) mx = std::max(mx, (unsigned)n);
  const std::vector<unsigned> ps = enumerate_primes(mx);
  std::vector<unsigned long long> out;
  out.reserve(ns.size());
  for (unsigned long long n : ns) {
    const auto it = std::upper_bound(ps.begin(), ps.end(), (unsigned)n);
    out.push_back((unsigned long long)(it - ps.begin()));
  }
  return out;
}
