#pragma once
// NeoLibrary の BlockDisjointSparseTable (neo/base/ds/range/BlockDisjointSparseTable.hpp)。
// 列を 16 個ずつの塊に分け、塊の中の左右からの積と、塊ごとの積の DisjointSparseTable を持つ。
// 前計算 O(N log (N / 16))、問い 1 つ O(1) (同じ塊に収まるときは 16 回以下の積)。
#include "common.hpp"
#include "neo/base/ds/range/BlockDisjointSparseTable.hpp"

struct Solver {
  int n;
  const vector<Aff> &a;
  const vector<pair<int, int>> &qs;
  vector<Aff> ans;

  Solver(int n_, const vector<Aff> &a_, const vector<pair<int, int>> &qs_) : n(n_), a(a_), qs(qs_) {}

  void run() {
    BlockDisjointSparseTable<AffMonoid> st(a);
    ans.resize(qs.size());
    for (size_t i = 0; i < qs.size(); ++i) ans[i] = st.prod(qs[i].first, qs[i].second);
  }

  const vector<Aff> &answer() const { return ans; }
};
