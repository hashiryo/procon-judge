#pragma once
// N = n - (k - 1) とすると a_n = [x^N] 1 / (1 - b x^j - c x^k)。k の回数 t について、
// N - t k が j で割り切れるとき s = (N - t k) / j として C(s + t, t) b^s c^t を足す。t は N / k <= 10^4 まで。
// 法 1000000037 は 421 × 563 × 4219 (素数ではない) なので、C は素数ごとに BinomialCoefficient (Lucas の定理) で求め、
// 中国剰余定理で合わせる。
#include "neo/algo/compute/nt/BinomialCoefficient.hpp"
#include "neo/base/core/nt/inv_gcd.hpp"
#include "neo/base/core/nt/mod64.hpp"

struct Solver {
  static constexpr u64 M = 1000000037;
  const vector<Query> &queries;
  vector<u32> ans;
  Solver(const vector<Query> &queries) : queries(queries) {}

  void run() {
    const int primes[3] = {421, 563, 4219};
    const BinomialCoefficient binom[3] = {BinomialCoefficient(421), BinomialCoefficient(563), BinomialCoefficient(4219)};
    u64 e[3];
    for (int i = 0; i < 3; ++i) e[i] = M / primes[i] * inv_mod<u64>(M / primes[i] % primes[i], primes[i]) % M;
    for (const auto &[n, j, k, b, c] : queries) {
      if (n + 1 < k) {
        ans.push_back(0);
        continue;
      }
      const u32 N = n - (k - 1);
      u64 res = 0, pc = 1;
      for (u32 t = 0; t <= N / k; ++t, pc = pc * c % M) {
        const u32 r = N - t * k;
        if (r % j) continue;
        const u32 s = r / j;
        u64 comb = 0;
        for (int i = 0; i < 3; ++i) comb += binom[i].nCr(s + t, t) * e[i];
        res = (res + comb % M * pow_mod(b, s, M) % M * pc) % M;
      }
      ans.push_back(res);
    }
  }

  const vector<u32> &answer() const { return ans; }
};
