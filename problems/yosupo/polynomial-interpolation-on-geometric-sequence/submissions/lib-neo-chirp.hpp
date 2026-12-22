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
 std::vector<Z> out;

 Solver(const std::vector<i64>& src, i64 aa, i64 rr)
     : a(Z::raw((unsigned)aa)), r(Z::raw((unsigned)rr)), y(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) y[i]= Z::raw((unsigned)src[i]);
 }

 void run() { out= interpolate_geometric(y, a, r); }

 std::vector<i64> answer() const {
  std::vector<i64> r(out.size());
  for (size_t i= 0; i < out.size(); ++i) r[i]= out[i].val();
  return r;
 }
};
