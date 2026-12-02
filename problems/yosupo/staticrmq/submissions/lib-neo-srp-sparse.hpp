#pragma once
// problems/_shared/srp/srp.hpp の StaticRangeProduct。M が using idempotent = void; を名乗るので SparseTable に選ばれる。
// 直に SparseTable を呼ぶ lib-neo-sparse-table.hpp と同じ束で比べる。
#include "pj.hpp"
#include "_shared/srp/srp.hpp"
struct Solver {
 struct Min {
  using T= u32;
  using idempotent= void;
  static T ti() { return ~T(0); }
  static T op(T a, T b) { return a < b ? a : b; }
 };
 srp::StaticRangeProduct<Min> st;
 explicit Solver(const vector<u32>& a): st(a) {}
 u32 query(int l, int r) const { return st.prod(l, r); }
};
