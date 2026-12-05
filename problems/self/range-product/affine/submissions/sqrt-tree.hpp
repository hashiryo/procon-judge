#pragma once
// Sqrt Tree。前計算 O(N log log N)、クエリ O(1) で op は 2 回 (AtCoder 講座「Sqrt Tree」と maspy さんの
// ds/sqrt_tree.hpp の形)。cand_sqrt_tree.hpp を AffMonoid で使う。NeoLibrary にはまだ置いていない候補なので、
// ヘッダは問題のディレクトリに置いてある。
#include "common.hpp"
#include "cand_sqrt_tree.hpp"
struct Solver {
  SqrtTree<AffMonoid> st;
  explicit Solver(const vector<Aff> &a) : st(a) {}
  Aff query(int l, int r) const { return st.prod(l, r); }
};
