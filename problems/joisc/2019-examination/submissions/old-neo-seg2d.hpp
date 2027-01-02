#pragma once
#include "common.hpp"
#include "neo/base/core/algebra/monoid/Sum.hpp"
#include "_shared/old-neo/PointSegmentTree2D.hpp"

// 比べる相手。NeoLibrary の 2027-01-02 までの PointSegmentTree2D の写し (_shared/old-neo/PointSegmentTree2D.hpp) を
// monoid::Sum<int> で使う。lib-neo.hpp と同じ Engine で、木の実装だけが違う。
struct Engine {
  old_neo::PointSegmentTree2D<monoid::Sum<int>> seg;

  explicit Engine(const set<array<int, 2>> &points) {
    vector<int> xc, yc;
    for (auto &p : points) xc.push_back(p[0]), yc.push_back(p[1]);
    seg = old_neo::PointSegmentTree2D<monoid::Sum<int>>(xc, yc, vector<int>(xc.size(), 0));
  }

  void add(int x, int y) { seg.mul(x, y, 1); }

  int count(int x, int y) { return seg.prod(x, y, INF, INF); }
};

using Solver = OfflineSolver<Engine>;
