#pragma once
// 愚直解。パスの頂点を 1 つずつ書き換える。突き合わせ専用で、提出ではない。n * q が小さい入力でだけ使う。
#include <array>
#include <vector>
#include "pj.hpp"
#include "_shared/tree/brute.hpp"
struct Solver {
  int n;
  std::vector<int> val;
  BruteTree bt;
  Solver(int n_, const std::vector<std::array<int, 2>> &es, const std::vector<int> &init)
      : n(n_), val(init), bt(n_, es, 0) {}
  void assign_path(int u, int v, int x) {
    for (int w : bt.path(u, v)) val[w] = x;
  }
  std::vector<int> answer() { return val; }
};
