#pragma once
#include "common.hpp"
#include "_shared/kd/Kd8.hpp"

// 8 分の KD 木 (_shared/kd/Kd8.hpp) で、静的な点集合の長方形の XOR を取る。1 点 1 ノードの kd-complete.hpp と書き比べる。
// kd-w8.hpp の葉を 16 点にした版。
struct Index {
  Kd8<int, 2, RangeXor, 16> kd;

  explicit Index(const vector<array<int, 3>> &pts) {
    vector<array<int, 2>> pt(pts.size());
    vector<int> v(pts.size());
    for (size_t i = 0; i < pts.size(); ++i) pt[i] = {pts[i][0], pts[i][1]}, v[i] = pts[i][2];
    kd = Kd8<int, 2, RangeXor, 16>(pt, v);
  }

  int query(int a, int b, int c, int d) { return kd.prod({a, c}, {b + 1, d + 1}); }
};

using Solver = GridSolver<Index>;
