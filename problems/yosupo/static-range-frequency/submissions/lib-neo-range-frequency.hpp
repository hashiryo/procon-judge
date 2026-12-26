#pragma once
// NeoLibrary の RangeFrequency (neo/base/ds/range/RangeFrequency.hpp)。値ごとの位置の列を二分探索する。
#include "pj.hpp"
#include "neo/base/ds/range/RangeFrequency.hpp"
struct Solver {
 RangeFrequency<int> rf;
 explicit Solver(const vector<int>& a): rf(a) {}
 int freq(int l, int r, int x) const { return rf.freq(l, r, x); }
};
