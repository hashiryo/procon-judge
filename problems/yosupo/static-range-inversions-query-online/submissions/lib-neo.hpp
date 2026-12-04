#pragma once
// NeoLibrary の RangeInversions<int> (neo/base/ds/range/RangeInversions.hpp。平方分割で 4 つの表を持つ) を
// 呼ぶだけの薄い包み。同じ問題の blocks.hpp を型にまとめたもの。
#include <vector>

#include "pj.hpp"
#include "neo/base/ds/range/RangeInversions.hpp"

struct Solver {
 RangeInversions<int> inv;

 explicit Solver(const std::vector<int>& a): inv(a) {}

 long long query(int l, int r) { return inv.query(l, r); }
};
