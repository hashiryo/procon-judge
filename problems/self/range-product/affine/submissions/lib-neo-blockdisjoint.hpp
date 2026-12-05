#pragma once
// NeoLibrary の BlockDisjointSparseTable (neo/base/ds/range/BlockDisjointSparseTable.hpp)。
// 列を 16 個ずつの塊に分け、塊の中の左からの累積と右からの累積と、塊ごとの積の DisjointSparseTable を持つ。
// 前計算 O(N log (N / 16))、1 回の問いは O(1) で op は 1 回 (同じ塊に収まるときは 16 回以下)。
#include "common.hpp"
#include "neo/base/ds/range/BlockDisjointSparseTable.hpp"
struct Solver {
  BlockDisjointSparseTable<AffMonoid> st;
  explicit Solver(const vector<Aff> &a) : st(a) {}
  Aff query(int l, int r) const { return st.prod(l, r); }
};
