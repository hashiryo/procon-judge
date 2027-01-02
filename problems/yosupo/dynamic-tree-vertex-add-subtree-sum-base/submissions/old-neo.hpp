#pragma once
#include "pj.hpp"
#include "_shared/old-neo/LinkCutTree.hpp"

// 比べる相手。NeoLibrary の 2027-01-02 までの SubtreeLinkCutTree (_shared/old-neo/LinkCutTree.hpp に写し) を使う。
// 可換群 (逆元あり) を受ける。
struct Solver {
  struct SumG {
    using T = i64;
    using commute = void;
    static T ti() { return 0; }
    static T op(T a, T b) { return a + b; }
    static T inv(T a) { return -a; }
  };
  old_neo::SubtreeLinkCutTree<SumG> lct;
  Solver(int n, const vector<i64> &a, const vector<pair<int, int>> &edges): lct(n, edges, a) {}
  void cut(int u, int v) { lct.cut(u, v); }
  void link(int u, int v) { lct.link(u, v); }
  void add(int v, i64 x) { lct.add(v, x); }
  i64 subtree_sum(int v, int p) { return lct.prod_subtree(v, p); }
};
