#pragma once
// 区間ごとの多項式で数える (problems/_shared/gridsum/count.hpp)。答えは 501^5 以下なので、二項係数もそのまま 128 bit で求める。
#include "_shared/gridsum/count.hpp"

struct Solver {
  const vector<Query> &queries;
  vector<u64> ans;
  Solver(const vector<Query> &queries) : queries(queries) {}

  static __int128 binom(long long n, int r) {
    __int128 x = 1;
    for (int i = 0; i < r; ++i) x = x * (n - i) / (i + 1);
    return n < r ? 0 : x;
  }

  void run() {
    const GridSumCount grid(3);
    for (const Query &q : queries) {
      const long long R = q.b - q.a, s = q.n - 4 * q.a;
      if (s < 0 || s > 4 * R) ans.push_back(0);
      else if (R == 0) ans.push_back(1);
      else {
        __int128 total = 0;
        grid.for_each_term(R, s, [&](long long c, long long u, int i, long long v, int j) { total += c * binom(u, i) * binom(v, j); });
        ans.push_back((u64)total);
      }
    }
  }

  const vector<u64> &answer() const { return ans; }
};
