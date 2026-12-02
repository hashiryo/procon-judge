#pragma once
#include "pj.hpp"
#include "_shared/maxright/assignmin.hpp"

// 区間代入と区間最小の木の写し (problems/_shared/maxright/assignmin.hpp) を使う提出。max_right を、
// l への道の代入を配ってから根から境目を広げる O(log n) の形に直してある。偽になる節が見つかったら、
// 代入の残った部分木は一定になることを使って下りる。今の二分探索の版 (lib-neo) と比べるためのもの。
struct Solver {
  maxright::AssignMin<i64> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void assign(int l, int r, i64 x) { seg.apply(l, r, x); }
  int first_less(int l, i64 x) { return seg.max_right(l, [x](i64 v) { return v >= x; }); }
};
