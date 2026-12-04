#pragma once
// NeoLibrary の RangeLIS (neo/base/ds/range/RangeLIS.hpp。doubling の seaweed の行を WaveletMatrix に載せる) を
// 呼ぶだけの薄い包み。同じ問題の lib-neo-wm-fast.hpp と同じ中身を、型にまとめたもの。
#include <vector>

#include "pj.hpp"
#include "neo/base/ds/range/RangeLIS.hpp"

struct Solver {
 RangeLIS lis;

 explicit Solver(const std::vector<int>& p): lis(p) {}

 int query(int l, int r) { return lis.query(l, r); }
};
