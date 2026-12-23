#pragma once
// NeoLibrary の sample_points_shift (neo/base/core/poly/sample_shift.hpp) を、既定の核 (neo/base/core/convolve/ntt.hpp) で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/sample_shift.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> y;
 Z c;
 int m;
 std::vector<Z> out;

 Solver(const std::vector<i64>& a, i64 cv, int mv): y(a.size()), c(Z::raw((unsigned)cv)), m(mv) {
  for (size_t i= 0; i < a.size(); ++i) y[i]= Z::raw((unsigned)a[i]);
 }

 void run() { out= sample_points_shift(y, c, m); }

 std::vector<i64> values() const {
  std::vector<i64> r(out.size());
  for (size_t i= 0; i < out.size(); ++i) r[i]= out[i].val();
  return r;
 }
};
