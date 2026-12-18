// NeoLibrary の power_diagram の整数の入力の版 (3 次元凸包の下側の面から作る O(N log N)) を使う提出。
#pragma once
#include <array>
#include <vector>
#include "neo/algo/compute/geo/power_diagram.hpp"

struct Solver {
  using R = long double;
  std::vector<Point<long long>> ps;
  std::vector<long long> ws;
  Convex<R> box;
  std::vector<long double> ans;

  Solver(const vector<array<i64, 2>> &p, const vector<i64> &w, const array<i64, 4> &b) {
    const int n = (int)p.size();
    ps.resize(n), ws.resize(n);
    for (int i = 0; i < n; ++i) ps[i] = Point<long long>{p[i][0], p[i][1]}, ws[i] = w[i];
    box = Convex<R>(std::vector<Point<R>>{{(R)b[0], (R)b[1]}, {(R)b[2], (R)b[1]}, {(R)b[2], (R)b[3]}, {(R)b[0], (R)b[3]}});
  }

  void run() {
    const auto cells = power_diagram(ps, ws, box);
    ans.assign(ps.size(), 0);
    for (size_t i = 0; i < cells.size(); ++i) {
      const auto &c = cells[i];
      if (c.size() < 3) continue;
      // 面積は頂点 0 を引いた座標で足す。座標が 10^8 ずれていても桁が落ちないように。
      R a2 = 0;
      for (size_t k = 0; k < c.size(); ++k) {
        const auto &a = c[k], &b = c[(k + 1) % c.size()];
        a2 += (a.x - c[0].x) * (b.y - c[0].y) - (a.y - c[0].y) * (b.x - c[0].x);
      }
      if (a2 > 0) ans[i] = (long double)(a2 / 2);
    }
  }

  const std::vector<long double> &answer() const { return ans; }
};
