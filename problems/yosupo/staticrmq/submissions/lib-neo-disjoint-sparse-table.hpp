#pragma once
// NeoLibrary の DisjointSparseTable (neo/base/ds/range/DisjointSparseTable.hpp)。Library の DisjointSparseTable と
// 同じく、2 の冪に切り上げて段 h では幅 2^(h + 1) の塊ごとに真ん中から左と右へ畳み、問いは l と r - 1 の最上位の
// 違う bit の段の 2 つを引く。std::function を通さず、段は 1 本の配列に詰める。演算は、using T と static T op(T, T)
// を持つ struct で渡す。
#include "pj.hpp"
#include "neo/base/ds/range/DisjointSparseTable.hpp"
struct Solver {
 struct Min {
  using T= u32;
  static T op(T x, T y) { return x < y ? x : y; }
 };
 DisjointSparseTable<Min> st;
 explicit Solver(const vector<u32>& a): st(a) {}
 u32 query(int l, int r) const { return st.prod(l, r); }
};
