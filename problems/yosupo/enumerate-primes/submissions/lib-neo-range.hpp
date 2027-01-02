#pragma once
// NeoLibrary の enumerate_primes_between (neo/base/core/nt/range_primes.hpp) で [0, N] の素数を作り、
// enumerate_primes と同じ (π(N), B 番目から A 個おきの素数) の形にまとめる。
#include "../common.hpp"
#include "neo/base/core/nt/range_primes.hpp"

inline std::pair<u32, std::vector<u32>> run(u32 N, u32 A, u32 B) {
 const std::vector<unsigned long long> ps = enumerate_primes_between(0, N);
 std::vector<u32> pick;
 if (A) {
  for (size_t i = B; i < ps.size(); i += A) pick.push_back((u32)ps[i]);
 }
 return {(u32)ps.size(), std::move(pick)};
}
