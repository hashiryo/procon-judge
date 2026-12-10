#pragma once
#include <vector>

#include "neo/algo/count/nt/sum_on_primes.hpp"

// NeoLibrary の min_25 篩 (sum_on_primes.hpp) で S_k(n) = Σ_{i≤n} d(i^k) mod 2^64 を求める提出。
// f(p^e) = ke + 1 なので Σ_{p≤v} f(p) = (k+1)π(v)。π の表を sums_of_powers_on_primes<u64>(n, 0) で作り、
// k+1 倍して multiplicative_sum に渡す。値は mod 2^64 の u64 で回す。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns,
                                           const std::vector<unsigned long long> &ks) {
  std::vector<unsigned long long> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i) {
    const unsigned long long k = ks[i];
    auto P = sums_of_powers_on_primes<unsigned long long>(ns[i], 0);
    P[0] *= k + 1;
    r[i] = multiplicative_sum<unsigned long long>(
        P[0], [k](unsigned long long, unsigned e) { return k * (unsigned long long)e + 1; });
  }
  return r;
}
