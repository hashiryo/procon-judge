#pragma once
// NeoLibrary の BlockSparseTable (neo/base/ds/range/BlockSparseTable.hpp)。
// 冪等の印つきの自前の最小を、16 個ずつの塊の中の pre と suf、塊の積の SparseTable で持つ。
// 直に SparseTable を呼ぶ lib-neo-sparse-table.hpp、直に RangeMin を呼ぶ lib-neo.hpp と同じ束で比べる。
#include "pj.hpp"
#include "neo/base/ds/range/BlockSparseTable.hpp"
struct Solver {
 struct Min {
  using T= u32;
  using idempotent= void;  // 冪等 (op(a, a) = a) の印
  static T op(T a, T b) { return a < b ? a : b; }
 };
 BlockSparseTable<Min> st;
 explicit Solver(const vector<u32>& a): st(a) {}
 u32 query(int l, int r) const { return st.prod(l, r); }
};
