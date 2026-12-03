#pragma once
// NeoLibrary の StaticRangeProduct (neo/base/ds/range/StaticRangeProduct.hpp)。
// M が using idempotent = void; を名乗るので BlockSparseTable に選ばれる。
// 直に SparseTable を呼ぶ lib-neo-sparse-table.hpp と同じ束で比べる。
#include "pj.hpp"
#include "neo/base/ds/range/StaticRangeProduct.hpp"
struct Solver {
 struct Min {
  using T= u32;
  using idempotent= void;
  static T ti() { return ~T(0); }
  static T op(T a, T b) { return a < b ? a : b; }
 };
 StaticRangeProduct<Min> st;
 explicit Solver(const vector<u32>& a): st(a) {}
 u32 query(int l, int r) const { return st.prod(l, r); }
};
