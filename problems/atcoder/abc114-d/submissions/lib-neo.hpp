#pragma once
#include "neo/base/core/nt/enumerate_primes.hpp"

// NeoLibrary の enumerate_primes で N 以下の素数を取り、N! の素数 p の指数を
// Legendre の式 e = Σ_{k>=1} floor(N / p^k) で出す。75 個の約数を持つ数の形は
// p^74、p^24 q^2、p^14 q^4、p^4 q^4 r^2 の 4 つだけなので、指数が 2、4、14、24、74
// 以上の素数の個数 c2、c4、c14、c24、c74 から数える。
inline long long run(int n) {
  long long c2 = 0, c4 = 0, c14 = 0, c24 = 0, c74 = 0;
  for (unsigned p : enumerate_primes((unsigned)n)) {
    int e = 0;
    for (unsigned long long q = p; q <= (unsigned long long)n; q *= p) e += n / (int)q;
    c2 += e >= 2, c4 += e >= 4, c14 += e >= 14, c24 += e >= 24, c74 += e >= 74;
  }
  return c74 + c24 * (c2 - 1) + c14 * (c4 - 1) + c4 * (c4 - 1) / 2 * (c2 - 2);
}
