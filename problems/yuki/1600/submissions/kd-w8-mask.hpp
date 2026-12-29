#pragma once
#include "common.hpp"
#include "_shared/kd/Kd8.hpp"

// 8 分の KD 木 (_shared/kd/Kd8.hpp) で、静的な点集合の長方形の最小を取る。1 点 1 ノードの kd-complete.hpp と書き比べる。
// kd-w8.hpp の選ばれていない所に単位元を畳む版 (MASK)。
struct Index {
  Kd8<int, 2, RangeMin, 8, true> kd;

  explicit Index(const vector<array<int, 3>> &xyw) {
    vector<array<int, 2>> pt(xyw.size());
    vector<int> v(xyw.size());
    for (size_t i = 0; i < xyw.size(); ++i) pt[i] = {xyw[i][0], xyw[i][1]}, v[i] = xyw[i][2];
    kd = Kd8<int, 2, RangeMin, 8, true>(pt, v);
  }

  int min_in(int x0, int x1, int y0, int y1) { return kd.prod({x0, y0}, {x1, y1}); }
};

using Solver = DetourSolver<Index>;
