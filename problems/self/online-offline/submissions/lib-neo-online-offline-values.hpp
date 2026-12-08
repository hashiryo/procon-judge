#pragma once
// NeoLibrary のオンライン・オフライン変換 (online_offline_dp) と、単調な行最小の値だけを返す形
// (monotone_minima_bounded_values)。induce の中では最小の値がそのまま要るので、添字から値を
// 引き直さないこちらを使う。費用関数の評価は O(N log^2 N) 回。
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
      auto best = monotone_minima_bounded_values<i64>(
          r - m, value, [](int) { return 0; }, [w = m - l](int) { return w; });
      for (int y = 0; y < r - m; ++y)
        if (best[y] < dp[m + y]) dp[m + y] = best[y];
    });
    ans = dp[n];
  }

  i64 answer() const { return ans; }
};
