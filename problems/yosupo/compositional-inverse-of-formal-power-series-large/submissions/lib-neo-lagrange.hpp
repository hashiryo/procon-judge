#pragma once
// NeoLibrary の compose_inv (Lagrange 反転の道、Bostan–Mori で [x^m] f^i をまとめて出す)。既定の核で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/compose_inv.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 int n;
 std::vector<Z> a;
 std::vector<Z> out;

 explicit Solver(const std::vector<i64>& src): n(int(src.size())), a(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) a[i]= Z::raw((unsigned)src[i]);
 }

 void run() { out= compose_inv(a, n); }

 std::vector<i64> answer() const {
  std::vector<i64> r(out.size());
  for (size_t i= 0; i < out.size(); ++i) r[i]= out[i].val();
  return r;
 }
};
