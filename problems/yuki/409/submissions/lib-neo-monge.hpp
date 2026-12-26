#pragma once
#include <algorithm>
#include "common.hpp"
#include "neo/algo/optimize/monge/monge_shortest_paths.hpp"

// 費用行列が Monge であることを使う O(n) の最短路 (NeoLibrary の monge_shortest_paths)。費用関数の評価は O(N) 回で、
// lib-neo-larsch.hpp (larsch_dp、O(N log N) 回) と、評価の回数と 1 回あたりの手間の兼ね合いを比べるための提出。
struct Solver {
  i64 a, b, w;
  vector<i64> d;
  i64 ans = 0;

  Solver(i64 a, i64 b, i64 w, const vector<i64> &d) : a(a), b(b), w(w), d(d) {}

  void run() {
    const i64 n = (i64)d.size();
    auto cost = [&](int i, int j) {
      return d[i - 1] + b * (i - j) * (i - j - 1) / 2 - a * (i - j - 1);
    };
    auto dp = monge_shortest_paths((int)n + 1, [&](int j, int i) -> i64 { return cost(i, j); }).distances;
    ans = (i64)1e18;
    for (i64 i = 0; i <= n; ++i) ans = std::min(ans, dp[i] + tail(a, b, n, i));
    ans += w;
  }

  i64 answer() const { return ans; }
};
