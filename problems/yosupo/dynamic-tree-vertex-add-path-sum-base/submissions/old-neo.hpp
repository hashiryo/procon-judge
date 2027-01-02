#pragma once
#include "pj.hpp"
#include "_shared/old-neo/LinkCutTree.hpp"

// 比べる相手。NeoLibrary の 2027-01-02 までの LinkCutTree (_shared/old-neo/LinkCutTree.hpp に写し) を使う。
// 道の和は可換なので、逆向きの和は持たない。
struct Solver {
  struct SumM {
    using T = i64;
    using commute = void;
    static T ti() { return 0; }
    static T op(T a, T b) { return a + b; }
  };
  old_neo::LinkCutTree<SumM> lct;
  Solver(int n, const vector<i64> &a, const vector<pair<int, int>> &edges): lct(n, edges, a) {}
  void cut(int u, int v) { lct.cut(u, v); }
  void link(int u, int v) { lct.link(u, v); }
  void add(int v, i64 x) { lct.mul(v, x); }
  i64 prod(int u, int v) { return lct.prod(u, v); }
};
