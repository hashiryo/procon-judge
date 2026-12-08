#pragma once
// 手書きの分割統治 + 単調な行最小。dp[l..m) を確定させてから、m をまたぐ遷移を
// 「行の最小の列が行について単調な行列」の分割統治で処理し、そのあと dp[m..r) を解く。
// オンライン・オフライン変換 (neo/base/engine/query/online_offline_dp.hpp) と同じ順で、
// 枠組みを使わずに書いたもの。期待出力もこの提出が作る。
#include <algorithm>
#include <limits>
#include "common.hpp"

struct Solver {
  int n;
  i64 target;
  vector<i64> a, s;
  vector<i64> dp;
  i64 ans = 0;

  explicit Solver(int n, i64 target, const vector<i64> &a)
      : n(n), target(target), a(a) {
    s.assign(n + 1, 0);
    for (int i = 0; i < n; ++i) s[i + 1] = s[i] + a[i];
  }

  // 行 (m + y)、列 (l + x) の値を返す。列の dp は確定している。
  i64 value(int l, int m, int y, int x) const {
    const int i = l + x, j = m + y;
    return dp[i] + seg_cost(s, i, j, target);
  }

  void relax(int j, int i) {
    const i64 v = dp[i] + seg_cost(s, i, j, target);
    if (v < dp[j]) dp[j] = v;
  }

  // 行 y1..y2-1 の最小の列を、幅 [w1, w2) で探す。行の真ん中を走査して列を分け、
  // 上の行はその列まで、下の行はその列から、と範囲を狭めて再帰する。
  void minima(int y1, int y2, int w1, int w2, int l, int m) {
    if (y1 == y2) return;
    const int ym = (y1 + y2) / 2;
    int bx = w1;
    i64 bv = value(l, m, ym, w1);
    for (int x = w1 + 1; x < w2; ++x) {
      const i64 v = value(l, m, ym, x);
      if (v < bv) bv = v, bx = x;
    }
    relax(m + ym, l + bx);
    minima(y1, ym, w1, bx + 1, l, m);
    minima(ym + 1, y2, bx, w2, l, m);
  }

  void solve(int l, int r) {
    if (r - l <= 1) return;
    const int m = (l + r) / 2;
    solve(l, m);
    minima(0, r - m, 0, m - l, l, m);
    solve(m, r);
  }

  void run() {
    const i64 INF = std::numeric_limits<i64>::max() / 4;
    dp.assign(n + 1, INF);
    dp[0] = 0;
    solve(0, n + 1);
    ans = dp[n];
  }

  i64 answer() const { return ans; }
};
