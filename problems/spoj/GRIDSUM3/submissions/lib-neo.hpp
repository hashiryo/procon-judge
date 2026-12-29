#pragma once
// 区間ごとの多項式で数える (problems/_shared/gridsum/count.hpp)。二項係数は、合成数の法を受ける BinomialCoefficient で求める。
#include "_shared/gridsum/count.hpp"
#include "neo/algo/compute/nt/BinomialCoefficient.hpp"

struct Solver {
  static constexpr long long MOD = 479001600;
  const vector<Query> &queries;
  vector<u64> ans;
  Solver(const vector<Query> &queries) : queries(queries) {}

  void run() {
    const GridSumCount grids[4] = {GridSumCount(2), GridSumCount(3), GridSumCount(4), GridSumCount(5)};
    const BinomialCoefficient binom(MOD);
    for (const Query &q : queries) {
      const long long R = q.b - q.a, s = q.n - 4 * q.a;
      if (s < 0 || s > 4 * R) ans.push_back(0);
      else if (R == 0) ans.push_back(1);
      else {
        long long total = 0;
        grids[q.k - 2].for_each_term(R, s, [&](long long c, long long u, int i, long long v, int j) {
          total = (total + (c % MOD + MOD) * binom.nCr(u, i) % MOD * binom.nCr(v, j)) % MOD;
        });
        ans.push_back(total);
      }
    }
  }

  const vector<u64> &answer() const { return ans; }
};
