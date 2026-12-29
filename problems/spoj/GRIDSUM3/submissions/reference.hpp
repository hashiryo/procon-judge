#pragma once
// 参照実装。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない。
// 提出と同じ区間ごとの多項式だが、二項係数は下降階乗を (r! × 法) で割った余りで求めてから r! で割る。
#include "_shared/gridsum/count.hpp"

struct Solver {
  static constexpr unsigned long long MOD = 479001600;
  const vector<Query> &queries;
  vector<u64> ans;
  Solver(const vector<Query> &queries) : queries(queries) {}

  static u64 binom(long long n, int r) {
    if (n < r) return 0;
    u64 fact = 1;
    for (int i = 2; i <= r; ++i) fact *= i;
    u64 x = 1;
    for (int i = 0; i < r; ++i) x = (unsigned __int128)x * (u64)(n - i) % (MOD * fact);
    return x / fact % MOD;
  }

  void run() {
    const GridSumCount grids[4] = {GridSumCount(2), GridSumCount(3), GridSumCount(4), GridSumCount(5)};
    for (const Query &q : queries) {
      const long long R = q.b - q.a, s = q.n - 4 * q.a;
      if (s < 0 || s > 4 * R) ans.push_back(0);
      else if (R == 0) ans.push_back(1);
      else {
        u64 total = 0;
        grids[q.k - 2].for_each_term(R, s, [&](long long c, long long u, int i, long long v, int j) {
          const u64 cm = (c % (long long)MOD + (long long)MOD) % (long long)MOD;
          total = (total + cm * binom(u, i) % MOD * binom(v, j)) % MOD;
        });
        ans.push_back(total);
      }
    }
  }

  const vector<u64> &answer() const { return ans; }
};
