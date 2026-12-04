#pragma once
#include "pj.hpp"
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/ds/range/segtree/AddMin.hpp"

// 左から右へ、条件を満たす限り伸ばせるところまで伸ばす向きで降りる
// (max_right)。載せるのは区間最大と区間加算。
struct Solver {
  int n;
  vector<array<int, 3>> qs;
  vector<i64> ans;

  Solver(int n, const vector<array<int, 3>> &qs) : n(n), qs(qs) {}

  void run() {
    SegmentTree<monoid::AddMax<i64>> a(n + 1, [](int i) { return (i64)i; });
    SegmentTree<monoid::AddMax<i64>> b(n + 1, [](int i) { return (i64)i; });
    for (int q = (int)qs.size(); q--;) {
      auto [x, d, l] = qs[q];
      if (d == 1) {
        int i = a.max_right(0, [&](i64 v) { return v <= x; });
        b.apply(0, i, -2LL * l);
      } else {
        int i = b.max_right(0, [&](i64 v) { return v <= x; });
        a.apply(i, n + 1, 2LL * l);
      }
    }
    ans.resize(n);
    for (int i = 1; i <= n; ++i) ans[i - 1] = (a[i] - b[i]) / 2;
  }

  const vector<i64> &answer() const { return ans; }
};
