#pragma once
// NeoLibrary の併合と分裂のできるセグメント木 (MergeableSegmentTree<monoid::Sum<long long>>) を使う提出。
// 多重集合を値の個数の木で持ち、範囲の切り出しは split_value 2 回、併合は merge、個数の加算は mul、
// 範囲の個数は prod、k 番目は kth で引く。
#include "neo/base/core/algebra/monoid/Sum.hpp"
#include "neo/base/ds/range/MergeableSegmentTree.hpp"

struct Solver {
  int n;
  vector<long long> a;
  Solver(int n_, const vector<long long> &a_) : n(n_), a(a_) {}

  vector<long long> run(const vector<array<long long, 4>> &ops) {
    using Seg = MergeableSegmentTree<monoid::Sum<long long>>;
    Seg seg(n);
    vector<int> root{Seg::new_tree()};
    for (int i = 0; i < n; ++i)
      if (a[i]) root[0] = seg.mul(root[0], i, a[i]);
    vector<long long> ans;
    for (auto &e : ops) {
      const int p = (int)e[1];
      if (e[0] == 0) {
        // 値 x 以上 y 以下を切り出して新しい集合にする。
        auto [t1, t23] = seg.split_value(root[p], (int)e[2]);
        auto [t2, t3] = seg.split_value(t23, (int)e[3] + 1);
        root[p] = seg.merge(t1, t3);
        root.push_back(t2);
      } else if (e[0] == 1) {
        const int t = (int)e[2];
        root[p] = seg.merge(root[p], root[t]);
        root[t] = Seg::new_tree();
      } else if (e[0] == 2) {
        root[p] = seg.mul(root[p], (int)e[3], e[2]);
      } else if (e[0] == 3) {
        ans.push_back(seg.prod(root[p], (int)e[2], (int)e[3] + 1));
      } else {
        ans.push_back(seg.kth(root[p], e[2] - 1));
      }
    }
    return ans;
  }
};
