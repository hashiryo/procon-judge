// 愚直解 (crosscheck 用)。where は半直線の交差を数える数え方 (Polygon::where と同じ)、
// tangent は頂点の組を全部見る O(N^2)。小さい入力だけに使う。
#pragma once
#include <algorithm>
#include <array>
#include <vector>

struct Solver {
  int n;
  std::vector<std::array<i64, 2>> ps;

  explicit Solver(const vector<array<i64, 2>> &src) : n((int)src.size()), ps(src) {}

  int where(i64 x, i64 y) const {
    bool in = false;
    for (int i = n; i--;) {
      i64 ax = ps[i][0] - x, ay = ps[i][1] - y;
      const int j = i + 1 == n ? 0 : i + 1;
      i64 bx = ps[j][0] - x, by = ps[j][1] - y;
      if (ay > by) std::swap(ax, bx), std::swap(ay, by);
      const __int128 c = (__int128)ax * by - (__int128)ay * bx;
      if (c == 0 && (__int128)ax * bx + (__int128)ay * by <= 0) return 0;
      if (c < 0 && ay <= 0 && 0 < by) in = !in;
    }
    return in ? 1 : -1;
  }

  i64 extreme(i64 dx, i64 dy) const {
    __int128 mx = -((__int128)1 << 126);
    for (const auto &p : ps) mx = std::max(mx, (__int128)p[0] * dx + (__int128)p[1] * dy);
    return (i64)mx;
  }

  array<i64, 4> tangent(i64 x, i64 y) const {
    // すべての頂点が p から見て左 (または同じ向き) なら接点。右側だけならもう 1 本の接点。
    std::vector<char> le(n, 1), ge(n, 1);
    for (int i = 0; i < n; ++i)
      for (int j = 0; j < n; ++j) {
        const __int128 ax = ps[i][0] - x, ay = ps[i][1] - y;
        const __int128 bx = ps[j][0] - x, by = ps[j][1] - y;
        const __int128 c = ax * by - ay * bx;
        if (c > 0) ge[i] = 0;
        if (c < 0) le[i] = 0;
      }
    int a = -1, b = -1;
    for (int i = 0; i < n; ++i) {
      const int p = i == 0 ? n - 1 : i - 1;
      if (le[i] && !le[p]) a = i;
      if (ge[i] && !ge[p]) b = i;
    }
    if (a < 0 || b < 0) return {0, 0, 0, 0};
    i64 x1 = ps[a][0], y1 = ps[a][1], x2 = ps[b][0], y2 = ps[b][1];
    if (x2 < x1 || (x2 == x1 && y2 < y1)) std::swap(x1, x2), std::swap(y1, y2);
    return {x1, y1, x2, y2};
  }
};
