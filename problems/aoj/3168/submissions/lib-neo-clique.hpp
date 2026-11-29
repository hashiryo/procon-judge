#pragma once
#include "pj.hpp"
#include "neo/algo/optimize/clique/clique.hpp"

// 一般グラフ向けの最小頂点被覆。補グラフの最大クリークに落として枝刈り探索
// する。二部であることを使わないぶん、頂点数が増えると重くなる。
struct Solver {
  int n;
  vector<array<int, 2>> edges;
  i64 ans = 0;

  Solver(int n, const vector<array<int, 2>> &edges) : n(n), edges(edges) {}

  void run() { ans = (i64)min_vertex_cover(n, edges).size(); }

  i64 answer() const { return ans; }
};
