#pragma once
// problems/_shared/srp/block.hpp の BlockDisjointSparseTable。冪等の印の無い自前の最小を、16 個ずつの塊の中の pre と
// suf、塊の積の DisjointSparseTable で持つ。直に DisjointSparseTable を呼ぶ lib-neo-disjoint-sparse-table.hpp と
// 同じ束で比べる。
#include "pj.hpp"
#include "_shared/srp/block.hpp"
struct Solver {
 struct Min {
  using T= u32;
  static T op(T a, T b) { return a < b ? a : b; }
 };
 srp::BlockDisjointSparseTable<Min> st;
 explicit Solver(const vector<u32>& a): st(a) {}
 u32 query(int l, int r) const { return st.prod(l, r); }
};
