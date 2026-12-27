#pragma once
// 可換モノイドを受ける 2 次元の点の木 (_shared/seg2d/blk.hpp) を、最大で使う。点の番号は、並べた座標の二分探索で引く。
#include "common.hpp"
#include "_shared/seg2d/blk.hpp"
template <int G, bool FIX> struct Seg2dEngine {
 vector<array<int, 2>> ps;
 seg2d::Blocks<RangeMax, int, G, FIX> st;
 explicit Seg2dEngine(const map<array<int, 2>, i64>& points) {
  vector<int> x, y;
  vector<i64> v;
  for (const auto& [p, w] : points) ps.push_back(p), x.push_back(p[0]), y.push_back(p[1]), v.push_back(w);
  st = {x, y, v};
 }
 void mul(int l, int r, i64 s) { st.mul(int(std::lower_bound(ps.begin(), ps.end(), array<int, 2>{l, r}) - ps.begin()), s); }
 i64 max_in(int l, int r) { return st.prod(l, l, r + 1, r + 1); }
};
