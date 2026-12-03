#pragma once
// NeoLibrary の StaticRangeProduct (neo/base/ds/range/StaticRangeProduct.hpp)。
// M = monoid::Multiset<int, i64> は重み付きの view を返し、中で WaveletMatrixSum を使う。
// 重みは値そのもの。count_sum_le(x) で x 以下の数と和を 1 回の下りで出す。
// 直に WaveletMatrixSum::count_sum_le を呼ぶ lib-neo.hpp と同じ束で比べる。
#include "pj.hpp"
#include "neo/base/ds/range/StaticRangeProduct.hpp"
struct Solver {
 StaticRangeProduct<monoid::Multiset<int, i64>> wm;
 explicit Solver(const vector<int>& a): wm(a) {}
 pair<int, i64> count_sum(int l, int r, int x) const { return wm.range(l, r).count_sum_le(x); }
};
