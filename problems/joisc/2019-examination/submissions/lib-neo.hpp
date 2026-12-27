#pragma once
#include "common.hpp"
#include "neo/base/ds/2d/SegTree2D.hpp"

// 2 次元の点の木 (NeoLibrary の SegTree2D) に Z の降順で生徒を足しながら、右上の領域の総和を問い合わせる。点は座標で指す。
struct Engine {
  SegTree2D<RangeCount> seg;

  explicit Engine(const set<array<int, 2>> &points) {
    vector<int> xc, yc;
    for (auto &p : points) xc.push_back(p[0]), yc.push_back(p[1]);
    seg = SegTree2D<RangeCount>(xc, yc, vector<int>(xc.size(), 0));
  }

  void add(int x, int y) { seg.mul(x, y, 1); }

  int count(int x, int y) { return seg.prod(x, y, INF, INF); }
};

using Solver = OfflineSolver<Engine>;
