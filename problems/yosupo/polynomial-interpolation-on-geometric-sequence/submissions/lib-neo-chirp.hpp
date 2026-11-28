#pragma once
// NeoLibrary の interpolate_geometric (等比の窓の Lagrange、q-二項定理と middle_product) を既定の核で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/geometric.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 Z a, r;
 std::vector<Z> y;
 std::vector<i64> out;

 Solver(const std::vector<i64>& src, i64 aa, i64 rr)
     : a(Z::raw((unsigned)aa)), r(Z::raw((unsigned)rr)), y(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) y[i]= Z::raw((unsigned)src[i]);
 }

 void run() {
  const std::vector<Z> f= interpolate_geometric(y, a, r);
  out.resize(y.size());
  for (size_t i= 0; i < y.size(); ++i) out[i]= f[i].val();
 }

 std::vector<i64> answer() const { return out; }
};
