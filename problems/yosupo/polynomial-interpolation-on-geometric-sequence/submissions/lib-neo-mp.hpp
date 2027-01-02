#pragma once
// 等比の点 a r^i を並べて multipoint::interpolate (neo/base/core/poly/multipoint.hpp) で補間する。
// interpolate_geometric (等比の窓の Lagrange) と比べる。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/poly/multipoint.hpp"
#include "neo/base/core/convolve/ntt.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 Z a, r;
 std::vector<Z> y;
 std::vector<Z> out;

 Solver(const std::vector<i64>& src, i64 aa, i64 rr)
     : a(Z::raw((unsigned)aa)), r(Z::raw((unsigned)rr)), y(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) y[i]= Z::raw((unsigned)src[i]);
 }

 void run() {
  if (y.empty()) {
   out.clear();
   return;
  }
  std::vector<Z> xs(y.size());
  Z cur= a;
  for (size_t i= 0; i < y.size(); ++i) xs[i]= cur, cur*= r;
  out= interpolate(xs, y);
 }

 std::vector<i64> answer() const {
  std::vector<i64> v(out.size());
  for (size_t i= 0; i < out.size(); ++i) v[i]= out[i].val();
  return v;
 }
};
