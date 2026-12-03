#pragma once
// 方式を入力の形で選ぶ試作 (problems/_shared/multivariate/mv_proto.hpp) を問題の口で呼ぶ。
// ranked (各次元が 3 以下で 2 が 3 個以上のとき) > split (見積もりが graded より小さいとき) > 今の graded。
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

 void run() { h= mv_proto::multivariate_convolve_select<Ntt>(dim, f, g); }

 std::vector<i64> answer() const {
  std::vector<i64> r(h.size());
  for (size_t i= 0; i < h.size(); ++i) r[i]= h[i].val();
  return r;
 }
};
