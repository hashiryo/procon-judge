#pragma once
#include <vector>

#include "neo/base/core/nt/enumerate_primes.hpp"

// NeoLibrary の enumerate_primes(N, A, B) は、N 以下の素数の個数と、小さい方から B 番目
// (0 始まり) の素数から A 個おきの素数を返す。n 未満が本番なので N = n - 1 を渡し、
// A = 100、B = 0 で 1 個目、101 個目、… を受け取る。篩も取り出しもこの関数の中で行う。
inline std::vector<unsigned> run(unsigned n) {
  if (n <= 2) return {};
  return enumerate_primes(n - 1, 100, 0).second;
}
