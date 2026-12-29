#pragma once
#include "common.hpp"
#include "neo/base/ds/2d/PointSegmentTree2D.hpp"

// NeoLibrary の PointSegmentTree2D (モノイドを受ける 2 次元の点の木) で、点の max 更新と長方形の最大を取る。点は座標で指す。
struct Engine {
  PointSegmentTree2D<RangeMax> st;

  explicit Engine(const map<array<int, 2>, i64> &points) {
    vector<int> x, y;
    vector<i64> v;
    for (const auto &[p, s] : points) x.push_back(p[0]), y.push_back(p[1]), v.push_back(s);
    st = PointSegmentTree2D<RangeMax>(x, y, v);
  }

  void mul(int l, int r, i64 s) { st.mul(l, r, s); }

  i64 max_in(int l, int r) { return st.prod(l, l, r + 1, r + 1); }
};

using Solver = TriangleSolver<Engine>;
