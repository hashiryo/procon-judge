#pragma once
// NeoLibrary の区間加算・chmin・chmax・歴史最大の Beats (ChminChmaxAddHistoryTree) を使う提出。
// 加算は add、代入は chmax(z) と chmin(z) の 2 回で表す (どちらも履歴に max を重ねるので、
// 値が z になり、履歴は max(これまで, z) になる)。最大と歴史最大は prod の値で引く。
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
      if (e[0] == 0) ans.push_back(seg.prod(l, r).max);
      else if (e[0] == 1) ans.push_back(seg.prod(l, r).history_max);
      else if (e[0] == 2) seg.apply(l, r, M::add(e[3]));
      else seg.apply(l, r, M::chmax(e[3])), seg.apply(l, r, M::chmin(e[3]));
    }
    return ans;
  }
};
