#pragma once
// problems/_shared/srp/srp.hpp の StaticRangeProduct。M = Multiset<int, i64> の view で、x 以下の数と和を
// count_le(x) と sum_le(x) の 2 つの問いで出す。1 回で両方を出す問いを view に置かないときの速さを見るため。
#include "pj.hpp"
#include "_shared/srp/srp.hpp"
struct Solver {
 srp::StaticRangeProduct<srp::Multiset<int, i64>> wm;
 explicit Solver(const vector<int>& a): wm(a) {}
 pair<int, i64> count_sum(int l, int r, int x) const {
  auto v= wm.range(l, r);
  return {v.count_le(x), v.sum_le(x)};
 }
};
