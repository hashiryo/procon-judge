#pragma once
// NeoLibrary の StaticRangeProduct (neo/base/ds/range/StaticRangeProduct.hpp) に monoid::Min<int> を渡す。
// RangeMin は unsigned の列しか受けないので、口が構築子で符号の bit を反転した写しを当て、prod の答えを逆の写しで戻す。
// 直に RangeMin を呼ぶ lib-neo.hpp と同じ束で比べる (入力の u32 から int への写しの分だけ重い)。
#include "pj.hpp"
#include "neo/base/ds/range/StaticRangeProduct.hpp"
struct Solver {
 StaticRangeProduct<monoid::Min<int>> rm;
 explicit Solver(const vector<u32>& a): rm(to_int(a)) {}
 u32 query(int l, int r) const { return u32(rm.prod(l, r)); }
 private:
 static vector<int> to_int(const vector<u32>& a) {
  vector<int> b(a.size());
  for(size_t i= 0; i < a.size(); ++i) b[i]= int(a[i]);
  return b;
 }
};
