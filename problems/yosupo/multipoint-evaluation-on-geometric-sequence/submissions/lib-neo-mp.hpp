#pragma once
// 等比の点 a r^i を並べて multipoint::multipoint_eval (neo/base/core/poly/multipoint.hpp) で評価する。
// multipoint_eval_geometric (chirp-z) と比べる。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/poly/multipoint.hpp"
#include "neo/base/core/convolve/ntt.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 int m;
 Z a, r;
 std::vector<Z> c;
 std::vector<Z> out;

 Solver(const std::vector<i64>& src, i64 aa, i64 rr, int mm)
     : m(mm), a(Z::raw((unsigned)aa)), r(Z::raw((unsigned)rr)), c(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) c[i]= Z::raw((unsigned)src[i]);
 }

 void run() {
  std::vector<Z> xs(m);
  Z cur= a;
  for (int i= 0; i < m; ++i) xs[i]= cur, cur*= r;
  if (m == 0) out.clear();
  else if (c.empty()) out.assign(m, Z(0));
  else out= multipoint_eval(c, xs);
 }

 std::vector<i64> answer() const {
  std::vector<i64> v(out.size());
  for (size_t i= 0; i < out.size(); ++i) v[i]= out[i].val();
  return v;
 }
};
