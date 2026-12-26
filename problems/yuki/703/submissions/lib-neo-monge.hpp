#pragma once
#include "common.hpp"
#include "neo/algo/optimize/monge/monge_shortest_paths.hpp"

// 費用行列が Monge であることを使う O(n) の最短路 (NeoLibrary の monge_shortest_paths)。費用関数の評価は O(N) 回で、
// lib-neo-larsch.hpp (larsch_dp、O(N log N) 回) と、評価の回数と 1 回あたりの手間の兼ね合いを比べるための提出。
struct Solver {
  vector<i64> a, x, y;
  i64 ans = 0;

  Solver(const vector<i64> &a, const vector<i64> &x, const vector<i64> &y)
      : a(a), x(x), y(y) {}

  void run() {
    const int n = (int)a.size();
    auto w = [&](int i, int j) { return pen(x[j] - a[i - 1]) + pen(y[j]); };
    ans = monge_shortest_paths(n + 1, [&](int j, int i) -> i64 { return w(i, j); }).distances[n];
  }

  i64 answer() const { return ans; }
};
