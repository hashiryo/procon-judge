#pragma once
// problems/_shared/srp/srp.hpp の StaticRangeProduct に monoid::Min<int> を渡す。RangeMin は unsigned の列しか
// 受けないので、srp.hpp が構築子で符号の bit を反転した写しを当て、prod の答えを逆の写しで戻す。
// 直に RangeMin を呼ぶ lib-neo.hpp と同じ束で比べる (入力の u32 から int への写しの分だけ重い)。
#include "pj.hpp"
#include "_shared/srp/srp.hpp"
struct Solver {
 srp::StaticRangeProduct<monoid::Min<int>> rm;
 explicit Solver(const vector<u32>& a): rm(to_int(a)) {}
 u32 query(int l, int r) const { return u32(rm.prod(l, r)); }
 private:
 static vector<int> to_int(const vector<u32>& a) {
  vector<int> b(a.size());
  for(size_t i= 0; i < a.size(); ++i) b[i]= int(a[i]);
  return b;
 }
};
