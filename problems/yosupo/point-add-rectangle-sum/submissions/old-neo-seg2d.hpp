#pragma once
// 比べる相手。NeoLibrary の 2027-01-02 までの PointSegmentTree2D の写し (_shared/old-neo/PointSegmentTree2D.hpp) を
// monoid::Sum<i64> で使う。lib-neo-seg2d.hpp とループとモノイドは同じで、木の実装だけが違う。
#include "pj.hpp"
#include "neo/base/core/algebra/monoid/Sum.hpp"
#include "_shared/old-neo/PointSegmentTree2D.hpp"
struct Solver {
 int base= 0, adds= 0;
 old_neo::PointSegmentTree2D<monoid::Sum<i64>> t;
 static old_neo::PointSegmentTree2D<monoid::Sum<i64>> make(const vector<array<i64, 3>>& pts, const vector<array<int, 2>>& spots) {
  const int N= pts.size(), n= N + spots.size();
  vector<int> x(n), y(n);
  vector<i64> w(n, 0);
  for(int i= 0; i < N; ++i) x[i]= int(pts[i][0]), y[i]= int(pts[i][1]), w[i]= pts[i][2];
  for(size_t k= 0; k < spots.size(); ++k) x[N + k]= spots[k][0], y[N + k]= spots[k][1];
  return {x, y, w};
 }
 Solver(const vector<array<i64, 3>>& pts, const vector<array<int, 2>>& spots): base(pts.size()), t(make(pts, spots)) {}
 void add(int, int, i64 w) { t.mul(base + adds++, w); }
 i64 rect_sum(int l, int d, int r, int u) const { return t.prod(l, d, r, u); }
};
