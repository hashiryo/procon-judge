#pragma once
#include "pj.hpp"
#include "neo/base/ds/tree/OnlineDynamicConnectivity.hpp"

// オンラインの動的連結性 (HLT の段つき ETT)。
struct Solver {
  struct SumM {
    using T = i64;
    using commute = void;
    static T ti() { return 0; }
    static T op(T a, T b) { return a + b; }
  };
  OnlineDynamicConnectivity<SumM> odc;
  Solver(int n, const vector<i64> &a): odc(n) {
    for (int i = 0; i < n; ++i) odc.set(i, a[i]);
  }
  void link(int u, int v) { odc.link(u, v); }
  void cut(int u, int v) { odc.cut(u, v); }
  void add(int v, i64 x) { odc.set(v, odc[v] + x); }
  i64 component_sum(int v) { return odc.prod(v); }
};
