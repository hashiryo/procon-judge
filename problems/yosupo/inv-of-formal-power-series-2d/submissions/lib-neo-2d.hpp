#pragma once
// 2 変数の冪級数の逆元 (全次数の Newton と多変数の畳み込み)。既定の核で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "_shared/poly/inv2d.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 int n, m;
 std::vector<Z> a;
 std::vector<i64> out;

 Solver(const std::vector<i64>& src, int nn, int mm): n(nn), m(mm), a(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) a[i]= Z::raw((unsigned)src[i]);
 }

 void run() {
  const std::vector<Z> g= inv_2d<Ntt>(a, n, m);
  out.resize(g.size());
  for (size_t i= 0; i < g.size(); ++i) out[i]= g[i].val();
 }

 std::vector<i64> answer() const { return out; }
};
