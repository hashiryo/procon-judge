#pragma once
// 前計算 O(N) でクエリ O(α(N)) の形 (AtCoder 講座「静的な列の区間積クエリ」の 定理 6 の族)。
// UOJ の return20071007 の方法 (2024-10-26) を写した cand_alpha_tree.hpp を、AffMonoid で使う。
// NeoLibrary にはまだ置いていない候補なので、ヘッダは問題のディレクトリに置いてある。
#include "common.hpp"
#include "cand_alpha_tree.hpp"
struct Solver {
  AlphaTree<AffMonoid> st;
  explicit Solver(const vector<Aff> &a) : st(a) {}
  Aff query(int l, int r) const { return st.prod(l, r); }
};
