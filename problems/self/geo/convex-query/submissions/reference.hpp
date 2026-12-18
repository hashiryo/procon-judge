// 1 問い合わせ O(N) の参照実装。全頂点を見る。
#pragma once
#include <algorithm>
#include <array>
#include <vector>

struct Solver {
  int n;
  std::vector<std::array<i64, 2>> ps;

  explicit Solver(const vector<array<i64, 2>> &src) : n((int)src.size()), ps(src) {}

  // +1: 内, 0: 周上, -1: 外。頂点は反時計回りなので、どの辺でも p が左側にあるかを見る。
  int where(i64 x, i64 y) const {
    bool on = false;
    for (int i = 0; i < n; ++i) {
      const int j = i + 1 == n ? 0 : i + 1;
      const __int128 ax = ps[i][0] - x, ay = ps[i][1] - y;
      const __int128 bx = ps[j][0] - x, by = ps[j][1] - y;
      const __int128 c = ax * by - ay * bx;
      if (c < 0) return -1;
      if (c == 0 && ax * bx + ay * by <= 0) on = true;
    }
    return on ? 0 : 1;
  }

  // 内積の最大。全頂点を見る。
  i64 extreme(i64 dx, i64 dy) const {
    __int128 mx = -((__int128)1 << 126);
    for (const auto &p : ps) {
      const __int128 v = (__int128)p[0] * dx + (__int128)p[1] * dy;
      if (mx < v) mx = v;
    }
    return (i64)mx;
  }

  // 外の点 p から引いた接線の接点。p から見た向きの最小と最大の頂点で、同じ向きの頂点が
  // 続くときは反時計回りの並びで先頭の頂点を選ぶ。座標を辞書順に返す。
  array<i64, 4> tangent(i64 x, i64 y) const {
    int mn = 0, mx = 0;
    for (int i = 1; i < n; ++i) {
      if (cross3(mx, i, x, y) > 0) mx = i;
      if (cross3(mn, i, x, y) < 0) mn = i;
    }
    const int a = run_start(mn, x, y), b = run_start(mx, x, y);
    int i = std::min(a, b), j = std::max(a, b);
    i64 x1 = ps[i][0], y1 = ps[i][1], x2 = ps[j][0], y2 = ps[j][1];
    if (x2 < x1 || (x2 == x1 && y2 < y1)) std::swap(x1, x2), std::swap(y1, y2);
    return {x1, y1, x2, y2};
  }

 private:
  __int128 cross3(int i, int j, i64 x, i64 y) const {
    const __int128 ax = ps[i][0] - x, ay = ps[i][1] - y;
    const __int128 bx = ps[j][0] - x, by = ps[j][1] - y;
    return ax * by - ay * bx;
  }
  // k と同じ向きの頂点の並びの先頭 (反時計回りの並び)。
  int run_start(int k, i64 x, i64 y) const {
    int s = k;
    for (int step = 0; step < n; ++step) {
      const int p = s == 0 ? n - 1 : s - 1;
      const __int128 ax = ps[p][0] - x, ay = ps[p][1] - y;
      const __int128 bx = ps[k][0] - x, by = ps[k][1] - y;
      if (ax * by - ay * bx != 0 || ax * bx + ay * by <= 0) return s;
      s = p;
    }
    return s;
  }
};
