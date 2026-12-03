#pragma once
// split 方式を決め打ちで呼ぶ (problems/_shared/multivariate/mv_proto.hpp)。
// split の計画が立たない入力 (外に取る変数が無いか、作業の配列が上限を超える) は、
// 今の multivariate_convolve (graded) に回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "_shared/multivariate/mv_proto.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<int> dim;
 std::vector<Z> f, g, h;

 Solver(const std::vector<int>& d, const std::vector<i64>& a, const std::vector<i64>& b): dim(d), f(a.size()), g(b.size()) {
  for (size_t i= 0; i < a.size(); ++i) f[i]= Z::raw((unsigned)a[i]);
  for (size_t i= 0; i < b.size(); ++i) g[i]= Z::raw((unsigned)b[i]);
 }

 void run() {
  size_t n= 1;
  for (int d: dim) n*= d;
  const mv_proto::SplitPlan plan= mv_proto::plan_split(dim, n);
  if (plan.cost < 1e300) { h= mv_proto::split_convolve<Ntt>(dim, f, g, plan.outer); return; }
  h= multivariate_convolve<Ntt>(dim, f, g);
 }

 std::vector<i64> answer() const {
  std::vector<i64> r(h.size());
  for (size_t i= 0; i < h.size(); ++i) r[i]= h[i].val();
  return r;
 }
};
