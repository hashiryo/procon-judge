#pragma once
// 最小素因数が p の合成数は p × m (m >= p、m の最小素因数が p 以上) なので、
// S(N) = Σ_{p <= N} p + Σ_{p^2 <= N} p × (最小素因数が p 以上の m が [2, N/p] に何個あるか)。
// 素数の個数と和は MultiplicativePrefixSums の表で引き、後ろの個数は min_25 の篩の 2 段目と同じ再帰で数える。
#include <algorithm>
#include <cmath>
#include "neo/algo/count/nt/MultiplicativePrefixSums.hpp"
#include "neo/base/core/nt/enumerate_primes.hpp"

struct Solver {
  const vector<u64> &ns;
  vector<u64> ans;
  Solver(const vector<u64> &ns) : ns(ns) {}

  static u64 tri(u64 x) { return x & 1 ? x * ((x + 1) / 2) : (x / 2) * (x + 1); }

  static u64 solve(u64 n) {
    if (n < 2) return 0;
    u64 root = sqrtl((long double)n);
    while (root * root > n) --root;
    while ((root + 1) * (root + 1) <= n) ++root;
    const vector<u32> primes = enumerate_primes(root);
    const MultiplicativePrefixSums s(n);
    using P = PrimePowerSums<u64, 2>;
    const vector<P> ps = s.prime_prefix_sums([](u64 p) { return P({1, p}); }, [](u64 x) { return P({x, tri(x)}); });
    auto at = [&](u64 x) -> const P & { return ps[*s.index_of(x)]; };
    // [2, x] にある、最小素因数が primes[i] 以上の数の個数。x は ⌊N / k⌋ の形。
    auto rough = [&](auto &&self, u64 x, size_t i) -> u64 {
      if (i >= primes.size() || x < primes[i]) return x >= 2 ? (at(x).v[0] > i ? at(x).v[0] - i : 0) : 0;
      u64 res = at(x).v[0] - i;
      for (size_t j = i; j < primes.size() && (u64)primes[j] * primes[j] <= x; ++j) {
        const u64 p = primes[j];
        for (u64 pe = p; pe <= x / p; pe *= p) res += self(self, x / pe, j + 1) + 1;
      }
      return res;
    };
    u64 res = at(n).v[1];
    for (size_t i = 0; i < primes.size() && (u64)primes[i] * primes[i] <= n; ++i) res += primes[i] * rough(rough, n / primes[i], i);
    return res;
  }

  void run() {
    for (const u64 n : ns) ans.push_back(solve(n));
  }

  const vector<u64> &answer() const { return ans; }
};
