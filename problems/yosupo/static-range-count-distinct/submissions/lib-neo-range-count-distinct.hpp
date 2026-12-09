#pragma once
// NeoLibrary の RangeCountDistinct (neo/base/ds/range/RangeCountDistinct.hpp) をそのまま使う。中は、同じ値が前に出た
// 位置 + 1 の列を WaveletMatrix<int, false> に載せ、[l, r) のうち l + 1 未満のものを count_lt で数える形。
#include "pj.hpp"
#include "neo/base/ds/range/RangeCountDistinct.hpp"
struct Solver {
 RangeCountDistinct rcd;
 explicit Solver(const vector<int>& a): rcd(a) {}
 int count_distinct(int l, int r) { return rcd.query(l, r); }
};
