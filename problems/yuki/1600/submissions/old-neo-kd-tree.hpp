#pragma once
// 比べる相手。NeoLibrary の 2026-12-30 までの KdTree (_shared/old-neo/KdTree.hpp に写し) を使う。
#include "common.hpp"
#include "_shared/old-neo/KdTree.hpp"

// KD 木 (neo/base/ds/kd/KdTree.hpp、1 点 1 ノード) で、静的な点集合の長方形の最小を取る。
// 今の Library の KDTree を使う提出 (lib-kd-tree.hpp) と書き比べる。
struct Index {
  old_neo::KdTree<int, 2, RangeMin> kd;

  explicit Index(const vector<array<int, 3>> &xyw) {
    vector<array<int, 2>> pt(xyw.size());
    vector<int> v(xyw.size());
    for (size_t i = 0; i < xyw.size(); ++i) pt[i] = {xyw[i][0], xyw[i][1]}, v[i] = xyw[i][2];
    kd = old_neo::KdTree<int, 2, RangeMin>(pt, v);
  }

  int min_in(int x0, int x1, int y0, int y1) { return kd.prod({x0, y0}, {x1, y1}); }
};

using Solver = DetourSolver<Index>;
