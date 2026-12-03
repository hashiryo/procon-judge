#pragma once
// NeoLibrary の StaticRangeProduct (neo/base/ds/range/StaticRangeProduct.hpp)。
// M = monoid::Min<unsigned> は具体的な型の特殊化で RangeMin に選ばれる。
// 直に RangeMin を呼ぶ lib-neo.hpp と同じ束で比べる。
// 値の型は unsigned にする。RangeMin が受けるのは std::vector<unsigned> だけで、int を渡すと法則の道に回る。
#include "pj.hpp"
#include "neo/base/ds/range/StaticRangeProduct.hpp"
struct Solver {
 StaticRangeProduct<monoid::Min<u32>> rm;
 explicit Solver(const vector<u32>& a): rm(a) {}
 u32 query(int l, int r) const { return rm.prod(l, r); }
};
