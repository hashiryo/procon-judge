#pragma once
// NeoLibrary の inv_2d (平らな添字の Newton とランク 2 の巡回畳み込み) を既定の核で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/inv2d.hpp"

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
