#pragma once
// NeoLibrary の DirichletPrefixSums (reinsirk の sirkit-cpp-library の写し、CC0)。入出力は Q_N 昇順の累積和で、
// 判定の口とそのまま合う。
#include "common.hpp"
#include "neo/base/core/nt/DirichletPrefixSums.hpp"

struct Solver {
  u64 n;
  vector<u32> F, G, H;
  Solver(u64 n_, vector<u32> f, vector<u32> g) : n(n_), F(std::move(f)), G(std::move(g)) {}
  void run() { H = DirichletPrefixSumsMod<DC_MOD>(n).convolution(F, G); }
  const vector<u32> &answer() const { return H; }
};
