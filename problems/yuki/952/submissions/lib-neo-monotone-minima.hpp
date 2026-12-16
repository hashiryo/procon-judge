#pragma once
#include "common.hpp"
#include "neo/algo/optimize/monge/monotone_minima.hpp"

// 次に閉めるドア i を行、1 つ前に閉めたドア j を列にした費用の行列は totally
// monotone (行の最小を取る列が単調) なので、行ごとの最小の位置を分割統治で取る。
// 今の Library の lib-monotone-minima.hpp と同じ算法で、j >= i のセルを INF で埋める
// 代わりに、行の有効な範囲 [0, i) を渡せる monotone_minima_bounded_values を使う
// (範囲の外のセルを評価しない)。返るのは列ではなく最小の値なので、添字からの
// 引き直しも要らない。
struct MonotoneStep {
  const Cost &w;
  int n;

  MonotoneStep(const Cost &w, int n) : w(w), n(n) {}

  void operator()(const vector<i64> &dp, vector<i64> &ndp) {
    auto value = [&](int r, int j) { return dp[j] + w(r + 1, j); };
    auto best = monotone_minima_bounded_values<i64>(n + 1, value, [](int) { return 0; }, [](int r) { return r + 1; });
    for (int r = 0; r <= n; ++r) ndp[r + 1] = best[r];
  }
};

using Solver = DoorSolver<MonotoneStep>;
