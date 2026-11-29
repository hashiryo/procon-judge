#pragma once
#include "pj.hpp"
#include "neo/algo/optimize/clique/clique.hpp"

// 最小頂点被覆を直接求める。二部であることを使わない一般グラフ向けの実装で、
// 補グラフの最大クリークに落として枝刈り探索する。König の定理により、
// 二部グラフでは最小頂点被覆の大きさが最大マッチングの本数に一致する。
struct Solver {
  int x, y;
  vector<array<int, 2>> edges;
  i64 ans = 0;

  Solver(int x, int y, const vector<array<int, 2>> &edges)
      : x(x), y(y), edges(edges) {}

  void run() {
    vector<array<int, 2>> es = edges;
    for (auto &e : es) e[1] += x;
    ans = (i64)min_vertex_cover(x + y, es).size();
  }

  i64 answer() const { return ans; }
};
