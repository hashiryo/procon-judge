#pragma once
#include "pj.hpp"
#include "neo/algo/optimize/flow/MaxFlow.hpp"

// NeoLibrary の MaxFlow で最大流を流す。今の Library の lib-dinic.hpp と lib-push-relabel.hpp と
// 同じく、グラフを組むところも run() の中に置く。Neo の MaxFlow は 1 回目の flow を push-relabel で流す。
struct Solver {
  int n;
  vector<array<i64, 3>> edges;
  i64 ans = 0;

  Solver(int n, const vector<array<i64, 3>> &edges) : n(n), edges(edges) {}

  void run() {
    MaxFlow<i64> g(n);
    for (auto &e : edges) g.add_edge((int)e[0], (int)e[1], e[2]);
    ans = g.flow(0, n - 1);
  }

  i64 answer() const { return ans; }
};
