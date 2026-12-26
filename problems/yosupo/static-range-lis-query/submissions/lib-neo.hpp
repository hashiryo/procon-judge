#pragma once
// NeoLibrary の RangeLIS (neo/base/ds/range/RangeLIS.hpp。値の分割統治で作った seaweed の行を WaveletMatrix に載せる) を
// 呼ぶだけの薄い包み。
#include <vector>

#include "pj.hpp"
#include "neo/base/ds/range/RangeLIS.hpp"

struct Solver {
 RangeLIS lis;

 explicit Solver(const std::vector<int>& p): lis(p) {}

 int query(int l, int r) { return lis.query(l, r); }
};
