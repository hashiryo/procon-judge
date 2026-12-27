#pragma once
// 可換モノイドを受ける 2 次元の点の木 (_shared/seg2d/blk.hpp) を、和で使う。
#include "pj.hpp"
#include "_shared/seg2d/blk.hpp"
struct RangeSum {
 using T = i64;
 static T ti() { return 0; }
 static T op(T l, T r) { return l + r; }
};
template <int G, bool FIX> struct Seg2dSolver {
 using Tree = seg2d::Blocks<RangeSum, int, G, FIX>;
 int base = 0, adds = 0;
 Tree t;
 static Tree make(const vector<array<i64, 3>>& pts, const vector<array<int, 2>>& spots) {
  const int N = pts.size(), n = N + spots.size();
  vector<int> x(n), y(n);
  vector<i64> w(n, 0);
  for (int i = 0; i < N; ++i) x[i] = int(pts[i][0]), y[i] = int(pts[i][1]), w[i] = pts[i][2];
  for (size_t k = 0; k < spots.size(); ++k) x[N + k] = spots[k][0], y[N + k] = spots[k][1];
  return Tree(x, y, w);
 }
 Seg2dSolver(const vector<array<i64, 3>>& pts, const vector<array<int, 2>>& spots) : base(pts.size()), t(make(pts, spots)) {}
 void add(int, int, i64 w) { t.mul(base + adds++, w); }
 i64 rect_sum(int l, int d, int r, int u) const { return t.prod(l, d, r, u); }
};
