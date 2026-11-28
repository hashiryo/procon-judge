#pragma once
// 等比の窓の Lagrange で補間する (q-二項定理と middle_product)。既定の核で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "_shared/poly/geometric.hpp"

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
