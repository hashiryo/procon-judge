#pragma once
#include "pj.hpp"
#include "neo/base/ds/tree/LinkCutTree.hpp"

// 部分木の和を答える Link-Cut Tree。可換群 (逆元あり) を受ける。
struct Solver {
  struct SumG {
    using T = i64;
    using commute = void;
    static T ti() { return 0; }
    static T op(T a, T b) { return a + b; }
    static T inv(T a) { return -a; }
  };
  SubtreeLinkCutTree<SumG> lct;
  Solver(int n, const vector<i64> &a, const vector<pair<int, int>> &edges): lct(n, edges, a) {}
  void cut(int u, int v) { lct.cut(u, v); }
  void link(int u, int v) { lct.link(u, v); }
  void add(int v, i64 x) { lct.add(v, x); }
  i64 subtree_sum(int v, int p) { return lct.prod_subtree(v, p); }
};
