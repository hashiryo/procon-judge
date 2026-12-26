#pragma once
#include "pj.hpp"
#include "neo/base/ds/tree/LinkCutTree.hpp"

// Link-Cut Tree。道の和は可換なので、逆向きの和は持たない。
struct Solver {
  struct SumM {
    using T = i64;
    using commute = void;
    static T ti() { return 0; }
    static T op(T a, T b) { return a + b; }
  };
  LinkCutTree<SumM> lct;
  Solver(int n, const vector<i64> &a, const vector<pair<int, int>> &edges): lct(n, edges, a) {}
  void cut(int u, int v) { lct.cut(u, v); }
  void link(int u, int v) { lct.link(u, v); }
  void add(int v, i64 x) { lct.mul(v, x); }
  i64 prod(int u, int v) { return lct.prod(u, v); }
};
