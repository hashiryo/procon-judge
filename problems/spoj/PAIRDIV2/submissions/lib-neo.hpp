#pragma once
// y は N / gcd(x, N) の倍数なので、答えは Σ_{x <= a} ⌊b gcd(x, N) / N⌋。gcd(x, N) = d の x を約数のメビウス反転で数えると、
// h(d) = ⌊b d / N⌋ として Σ_{m | N} ⌊a / m⌋ (h * μ)(m) になる。h * μ は ArrayOnDivisors の約数のメビウス変換で作る。
#include "neo/base/core/nt/ArrayOnDivisors.hpp"

struct Solver {
  static constexpr long long MOD = 1000000000;
  const vector<array<u64, 3>> &queries;
  vector<u64> ans;
  Solver(const vector<array<u64, 3>> &queries) : queries(queries) {}

  void run() {
    for (const auto &[n, a, b] : queries) {
      ArrayOnDivisors<long long, long long> h(n);
      for (auto &[d, v] : h) v = (long long)((unsigned __int128)b * d / n % MOD);
      h.divisor_mobius();
      long long res = 0;
      for (auto &[m, v] : h) res = (res + (long long)(a / m % MOD) * ((v % MOD + MOD) % MOD)) % MOD;
      ans.push_back(res);
    }
  }

  const vector<u64> &answer() const { return ans; }
};
