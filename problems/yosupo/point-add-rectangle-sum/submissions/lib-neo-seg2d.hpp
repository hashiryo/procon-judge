#pragma once
// NeoLibrary の PointSegmentTree2D (可換モノイドを受ける 2 次元の点の木) を、和で使う。和だけなら lib-neo (PointAddRectangleSum) のほうが速い。
#include "pj.hpp"
#include "neo/base/ds/2d/PointSegmentTree2D.hpp"
struct RangeSum {
 using T= i64;
 static T ti() { return 0; }
 static T op(T l, T r) { return l + r; }
};
struct Solver {
 int base= 0, adds= 0;
 PointSegmentTree2D<RangeSum> t;
 static PointSegmentTree2D<RangeSum> make(const vector<array<i64, 3>>& pts, const vector<array<int, 2>>& spots) {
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
