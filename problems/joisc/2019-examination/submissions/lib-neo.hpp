#pragma once
#include "common.hpp"
#include "neo/base/core/algebra/monoid/Sum.hpp"
#include "neo/base/ds/2d/PointSegmentTree2D.hpp"

// 2 次元の点の木 (NeoLibrary の PointSegmentTree2D) に Z の降順で生徒を足しながら、右上の領域の総和を問い合わせる。点は座標で指す。
// 値は monoid::Sum<int> なので、和に特化した速い形 (PointAddRectangleSum と同じ wavelet matrix と段ごとの BIT) に切り替わる。
struct Engine {
  PointSegmentTree2D<monoid::Sum<int>> seg;

  explicit Engine(const set<array<int, 2>> &points) {
    vector<int> xc, yc;
    for (auto &p : points) xc.push_back(p[0]), yc.push_back(p[1]);
    seg = PointSegmentTree2D<monoid::Sum<int>>(xc, yc, vector<int>(xc.size(), 0));
  }

  void add(int x, int y) { seg.mul(x, y, 1); }

  int count(int x, int y) { return seg.prod(x, y, INF, INF); }
};

using Solver = OfflineSolver<Engine>;
