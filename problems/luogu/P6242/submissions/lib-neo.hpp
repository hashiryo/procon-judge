#pragma once
// NeoLibrary の区間加算・chmin・chmax・歴史最大の Beats (ChminChmaxAddHistoryTree) を使う提出。
// 区間加算は add、chmin は chmin を当て、和・最大・歴史最大は prod の値で引く。
#include "neo/base/ds/range/segtree/ChminChmaxAddHistory.hpp"

struct Solver {
  int n;
  vector<long long> a;
  Solver(int n_, const vector<long long> &a_) : n(n_), a(a_) {}

  vector<long long> run(const vector<array<long long, 4>> &ops) {
    using M = monoid::AddChminChmaxHistory<long long>;
    ChminChmaxAddHistoryTree<long long> seg(n, [&](int i) { return M::T(a[i]); });
    vector<long long> ans;
    for (auto &e : ops) {
      const int l = (int)e[1], r = (int)e[2];
      if (e[0] == 1) seg.apply(l, r, M::add(e[3]));
      else if (e[0] == 2) seg.apply(l, r, M::chmin(e[3]));
      else {
        const auto v = seg.prod(l, r);
        ans.push_back(e[0] == 3 ? v.sum : e[0] == 4 ? (long long)v.max : (long long)v.history_max);
      }
    }
    return ans;
  }
};
