#pragma once
#include "pj.hpp"
#include "neo/base/ds/tree/LinkCutTree.hpp"

constexpr u32 MOD = 998244353;
// 一次関数 f(x) = a x + b の積。f を先に、g をあとに当てる。
struct CompM {
  using T = pair<u32, u32>;
  static T ti() { return {1, 0}; }
  static T op(const T &f, const T &g) {
    return {u32((u64)g.first * f.first % MOD), u32(((u64)g.first * f.second + g.second) % MOD)};
  }
};
struct Solver {
  LinkCutTree<CompM> lct;
  Solver(int n, const vector<pair<u32, u32>> &a, const vector<pair<int, int>> &edges): lct(n, edges, a) {}
  void cut(int u, int v) { lct.cut(u, v); }
  void link(int u, int v) { lct.link(u, v); }
  void set(int v, u32 c, u32 d) { lct.set(v, {c, d}); }
  u32 prod(int u, int v, u32 x) {
    const auto f = lct.prod(u, v);
    return u32(((u64)f.first * x + f.second) % MOD);
  }
};
