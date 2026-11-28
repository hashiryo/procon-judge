#pragma once
// NeoLibrary の multipoint_eval_geometric (chirp-z) を既定の核で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/geometric.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 int m;
 Z a, r;
 std::vector<Z> c;
 std::vector<i64> out;

 Solver(const std::vector<i64>& src, i64 aa, i64 rr, int mm)
     : m(mm), a(Z::raw((unsigned)aa)), r(Z::raw((unsigned)rr)), c(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) c[i]= Z::raw((unsigned)src[i]);
 }

 void run() {
  const std::vector<Z> v= multipoint_eval_geometric(c, a, r, m);
  out.resize(m);
  for (int i= 0; i < m; ++i) out[i]= v[i].val();
 }

 std::vector<i64> answer() const { return out; }
};
