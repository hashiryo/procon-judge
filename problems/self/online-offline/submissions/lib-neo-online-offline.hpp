#pragma once
// NeoLibrary のオンライン・オフライン変換 (online_offline_dp) と、単調な行最小
// (monotone_minima)。左半分の dp を確定させてから、m をまたぐ遷移を単調な行最小で処理する。
// 費用関数の評価は O(N log^2 N) 回。
#include <limits>
#include "common.hpp"
#include "neo/algo/optimize/monge/monotone_minima.hpp"
#include "neo/base/engine/query/online_offline_dp.hpp"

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
    auto cost = [&](int i, int j) { return seg_cost(s, i, j, target); };
    online_offline_dp(n + 1, [&](int l, int m, int r) {
      // 行 m + y、列 l + x。左半分の dp は確定している。
      auto value = [&](int y, int x) { return dp[l + x] + cost(l + x, m + y); };
      auto best = monotone_minima<i64>(r - m, m - l, value);
      for (int y = 0; y < r - m; ++y) {
        const int i = l + best[y];
        const i64 v = dp[i] + cost(i, m + y);
        if (v < dp[m + y]) dp[m + y] = v;
      }
    });
    ans = dp[n];
  }

  i64 answer() const { return ans; }
};
