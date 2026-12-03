#pragma once
// graded の fused 形 (grade ごとに 1 回の畳み込みを回して足す) を決め打ちで呼ぶ
// (problems/_shared/multivariate/mv_proto.hpp)。今の multivariate_convolve との違いは、
// クラスどうしの点ごとの積 (k^2 本) をやめ、核の convolve_range に葉での積をまとめさせること。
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

 void run() { h= mv_proto::graded_fused<Ntt>(dim, f, g); }

 std::vector<i64> answer() const {
  std::vector<i64> r(h.size());
  for (size_t i= 0; i < h.size(); ++i) r[i]= h[i].val();
  return r;
 }
};
