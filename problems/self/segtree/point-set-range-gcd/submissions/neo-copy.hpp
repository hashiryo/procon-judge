#pragma once
#include "pj.hpp"
#include <numeric>
#include "_shared/old-neo/RangeAddRangeGcd.hpp"

// RangeAddRangeGcd の写し (old-neo) が持つ sirkit の SegmentTree を、最大公約数のモノイドでそのまま使う提出。
// 写しと同じ形の prod と set の速さを、公開の SegmentTree と比べるためのもの。
static constexpr i64 gcd_merge(i64 a, i64 b) { return std::gcd(a, b); }
static constexpr i64 gcd_zero() { return 0; }

struct Solver {
  old_neo::range_add_range_gcd_internal::SegmentTree<i64, gcd_merge, gcd_zero> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void set(int p, i64 x) { seg.set(p, x); }
  i64 gcd(int l, int r) { return seg.prod(l, r); }
};
