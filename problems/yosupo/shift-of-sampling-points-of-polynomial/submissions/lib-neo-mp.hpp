#pragma once
// 連続点 0..n-1 の値から、multipoint::interpolate (neo/base/core/poly/multipoint.hpp) で係数を求め、
// multipoint::multipoint_eval で c..c+m-1 の値を出す。sample_points_shift と比べる。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/poly/multipoint.hpp"
#include "neo/base/core/convolve/ntt.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> y;
 Z c;
 int m;
 std::vector<Z> out;

 Solver(const std::vector<i64>& a, i64 cv, int mv): y(a.size()), c(Z::raw((unsigned)cv)), m(mv) {
  for (size_t i= 0; i < a.size(); ++i) y[i]= Z::raw((unsigned)a[i]);
 }

 void run() {
  std::vector<Z> x(y.size());
  for (size_t i= 0; i < x.size(); ++i) x[i]= Z::raw((unsigned)i);
  const std::vector<Z> coeff = interpolate(x, y);
  std::vector<Z> xs(m);
  for (int j= 0; j < m; ++j) xs[j]= c + Z::raw((unsigned)j);
  out = multipoint_eval(coeff, xs);
 }

 std::vector<i64> values() const {
  std::vector<i64> r(out.size());
  for (size_t i= 0; i < out.size(); ++i) r[i]= out[i].val();
  return r;
 }
};
