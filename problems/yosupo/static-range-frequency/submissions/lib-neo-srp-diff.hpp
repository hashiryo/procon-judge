#pragma once
// NeoLibrary の StaticRangeProduct (neo/base/ds/range/StaticRangeProduct.hpp)。
// M = monoid::Multiset<int> の view で、x に等しい個数を count_le(x) - count_less(x) の差で出す。
// view に count(x) を足さないときの速さを見るため。
#include "pj.hpp"
#include "neo/base/ds/range/StaticRangeProduct.hpp"
struct Solver {
 StaticRangeProduct<monoid::Multiset<int>> wm;
 explicit Solver(const vector<int>& a): wm(a) {}
 int freq(int l, int r, int x) const {
  auto v= wm.range(l, r);
  return v.count_le(x) - v.count_less(x);
 }
};
