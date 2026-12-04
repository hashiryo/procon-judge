#pragma once
#include <map>
#include "common.hpp"
#include "neo/base/ds/2d/SegTree2D.hpp"

// 2 次元セグメント木 (Neo) に Z の降順で生徒を足しながら、右上の領域の総和を問い合わせる。
// set と mul は点の番号を受けるので、座標から番号を引く表を提出の側に持つ。
struct Engine {
  SegTree2D<RangeCount> seg;
  std::map<array<int, 2>, int> idx;

  explicit Engine(const set<array<int, 2>> &points) {
    vector<int> xc, yc, init;
    for (auto &p : points) idx[p] = (int)xc.size(), xc.push_back(p[0]), yc.push_back(p[1]), init.push_back(0);
    seg = SegTree2D<RangeCount>(xc, yc, init);
  }

  void add(int x, int y) { seg.mul(idx[{x, y}], 1); }

  int count(int x, int y) { return seg.prod(x, y, INF, INF); }
};

using Solver = OfflineSolver<Engine>;
