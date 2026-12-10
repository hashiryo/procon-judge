#pragma once
#include <vector>

#include "neo/algo/count/nt/sum_on_primes.hpp"

// NeoLibrary の min_25 篩 (sum_on_primes.hpp) で S_3(N) = Σ_{i≤N} d(i³) を求める提出。
// f(p^e) = 3e + 1 なので Σ_{p≤v} f(p) = 4π(v)。π の表は sums_of_powers_on_primes<u64>(N, 0) で作り、
// 4 倍して multiplicative_sum に渡す。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  std::vector<unsigned long long> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i) {
    auto P = sums_of_powers_on_primes<unsigned long long>(ns[i], 0);
    P[0] *= 4;
    r[i] = multiplicative_sum<unsigned long long>(P[0],
                                                  [](unsigned long long, unsigned e) { return 3ull * e + 1; });
  }
  return r;
}
