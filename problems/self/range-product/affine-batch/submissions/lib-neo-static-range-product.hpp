#pragma once
// NeoLibrary の StaticRangeProduct (neo/base/ds/range/StaticRangeProduct.hpp)。M の法則を見て中の構造を選ぶ。
// AffMonoid は可換でも冪等でもないので BlockDisjointSparseTable が選ばれ、前計算 O(N log (N / 16))、
// 問い 1 つ O(1) になる。
#include "common.hpp"
#include "neo/base/ds/range/StaticRangeProduct.hpp"

struct Solver {
  int n;
  const vector<Aff> &a;
  const vector<pair<int, int>> &qs;
  vector<Aff> ans;

  Solver(int n_, const vector<Aff> &a_, const vector<pair<int, int>> &qs_) : n(n_), a(a_), qs(qs_) {}

  void run() {
    StaticRangeProduct<AffMonoid> st(a);
    ans.resize(qs.size());
    for (size_t i = 0; i < qs.size(); ++i) ans[i] = st.prod(qs[i].first, qs[i].second);
  }

  const vector<Aff> &answer() const { return ans; }
};
