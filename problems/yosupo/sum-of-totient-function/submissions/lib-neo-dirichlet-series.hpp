#pragma once
#include "pj.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/DirichletSeries.hpp"

// ディリクレ級数の畳み込みで phi の累積和を作る。中身は今の Library の版 (lib-dirichlet-series.hpp) と同じで、
// 剰余を ZMod にしたもの。O(N^(2/3) log^(1/3) N)。
using Mint = ZMod<998244353>;

struct Solver {
  i64 n;
  Mint ans;

  explicit Solver(i64 n) : n(n) {}

  void run() { ans = get_phi<Mint>(n).sum(); }

  i64 answer() const { return ans.val(); }
};
