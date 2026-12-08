#pragma once
// 愚直解。全ての (i, j) を試す O(N^2) の DP。突き合わせ専用で、提出ではない。
#include <limits>
#include "common.hpp"

struct Solver {
  int n;
  i64 target;
  vector<i64> a, s;
  i64 ans = 0;

  explicit Solver(int n, i64 target, const vector<i64> &a)
      : n(n), target(target), a(a) {
    s.assign(n + 1, 0);
    for (int i = 0; i < n; ++i) s[i + 1] = s[i] + a[i];
  }

  void run() {
    const i64 INF = std::numeric_limits<i64>::max() / 4;
    vector<i64> dp(n + 1, INF);
    dp[0] = 0;
    for (int j = 1; j <= n; ++j)
      for (int i = 0; i < j; ++i) {
        const i64 v = dp[i] + seg_cost(s, i, j, target);
        if (v < dp[j]) dp[j] = v;
      }
    ans = dp[n];
  }

  i64 answer() const { return ans; }
};
