#pragma once
// neo の squarefree_count で n 以下の無平方数の個数を求める。
#include "neo/algo/count/nt/squarefree.hpp"

struct Solver {
  u64 n, res = 0;
  explicit Solver(u64 n_) : n(n_) {}
  void run() { res = squarefree_count(n); }
  u64 answer() const { return res; }
};
