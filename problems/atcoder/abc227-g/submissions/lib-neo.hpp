#pragma once
// NeoLibrary の factorize_between で、分子の区間 [N-K+1, N] と分母の [1, K] の指数の差を数える。
// M = max(⌊√N⌋, K) より大きい素数は、分子の 1 つの数にだけ指数 1 で現れるので、そのまま 2 倍する。
#include "neo/base/core/nt/factorize_between.hpp"

struct Solver {
  unsigned long long n, k;
  unsigned long long ans = 1;
  Solver(unsigned long long n, unsigned long long k) : n(n), k(k) {}

  void run() {
    constexpr unsigned long long MD = 998244353;
    if (k == 0) return;
    const unsigned long long m = std::max<unsigned long long>(isqrt_internal::isqrt(n), k);
    vector<int> e(m + 1, 0);
    factorize_between(n - k + 1, n, [&](std::size_t, unsigned long long p, int c) {
      if (p <= m) e[p] += c;
      else ans = ans * 2 % MD;
    });
    factorize_between(1, k, [&](std::size_t, unsigned long long p, int c) { e[p] -= c; });
    for (unsigned long long p = 2; p <= m; ++p)
      if (e[p]) ans = ans * (e[p] + 1) % MD;
  }

  unsigned answer() const { return unsigned(ans); }
};
