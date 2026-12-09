#pragma once
// NeoLibrary の LARSCH (larsch_dp)。費用行列が Monge なので、行を 1 つずつ確定させながら
// 最良の列を絞っていける。費用関数の評価は O(N log N) 回。
#include "common.hpp"
#include "neo/algo/optimize/monge/larsch_dp.hpp"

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
    // larsch_dp は w(行 i, 列 j) を j < i で呼ぶ。
    auto w = [&](int i, int j) { return seg_cost(s, j, i, target); };
    ans = larsch_dp<i64>(n, w)[n];
  }

  i64 answer() const { return ans; }
};
