#pragma once
#include "pj.hpp"
#include "_shared/maxright/addsum.hpp"

// 区間加算と区間和の木の写し (problems/_shared/maxright/addsum.hpp) を使う提出。max_right を、2 本の木の
// 累積を道に沿って足しながら各境目で S(x) = S0[x] + x B1(x) - B2(x) を出す O(log n) の下り方に直してある。
// 今の二分探索の版 (lib-neo) と比べるためのもの。
struct Solver {
  maxright::AddSum<i64> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void add(int l, int r, i64 x) { seg.apply(l, r, x); }
  int max_right(int l, i64 k) { return seg.max_right(l, [k](i64 v) { return v <= k; }); }
};
