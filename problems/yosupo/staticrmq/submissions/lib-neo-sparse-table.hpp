#pragma once
// NeoLibrary の SparseTable (neo/base/ds/range/SparseTable.hpp)。Library の SparseTable と同じく、段 k に幅 2^k の
// 区間の最小を並べ、長さの最上位の bit の段の 2 区間を重ねて引く。段は 1 本の配列に詰め、1 MB 以上は 2 MB 境界に
// 置いて huge page を頼む。演算は、using T と static T op(T, T) を持つ struct で渡す。
#include "pj.hpp"
#include "neo/base/ds/range/SparseTable.hpp"
struct Solver {
 struct Min {
  using T= u32;
  static T op(T x, T y) { return x < y ? x : y; }
 };
 SparseTable<Min> st;
 explicit Solver(const vector<u32>& a): st(a) {}
 u32 query(int l, int r) const { return st.prod(l, r); }
};
