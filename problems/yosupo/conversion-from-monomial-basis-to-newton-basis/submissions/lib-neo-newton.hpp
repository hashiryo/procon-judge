#pragma once
// NeoLibrary の monomial_to_newton (部分積木と転置の降下) を既定の核で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/newton_basis.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> a, p;
 std::vector<i64> out;

 Solver(const std::vector<i64>& aa, const std::vector<i64>& pp): a(aa.size()), p(pp.size()) {
  for (size_t i= 0; i < aa.size(); ++i) a[i]= Z::raw((unsigned)aa[i]);
  for (size_t i= 0; i < pp.size(); ++i) p[i]= Z::raw((unsigned)pp[i]);
 }

 void run() {
  const std::vector<Z> b= monomial_to_newton(a, p);
  out.resize(b.size());
  for (size_t i= 0; i < b.size(); ++i) out[i]= b[i].val();
 }

 std::vector<i64> answer() const { return out; }
};
