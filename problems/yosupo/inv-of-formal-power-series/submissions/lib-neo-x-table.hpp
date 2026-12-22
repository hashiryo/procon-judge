#pragma once
// 時間の内訳を見る実験。使う長さのひねりの表を、測る前に作っておく。
// 既定の核 (ntt.hpp が選ぶ AVX2。x86 は intrinsics、arm は SIMDe) で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/poly/fps.hpp"
#include "neo/base/core/convolve/ntt.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> a, b;

 explicit Solver(const std::vector<i64>& src): a(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) a[i]= Z::raw((unsigned)src[i]);
  using Kern= kernel_t<convolve_internal::Auto, Z>;
  for (int l= 64; l <= fps::fps_internal::length(int(a.size())); l*= 2) {
   std::vector<Z> t(l, Z(1));
   Kern::forward(t.data(), l), Kern::mul(t.data(), t.data(), t.data(), l), Kern::inverse(t.data(), l);
  }
 }

 void run() { b= fps::inv(a, int(a.size())); }

 std::vector<i64> answer() const {
  std::vector<i64> r(b.size());
  for (size_t i= 0; i < b.size(); ++i) r[i]= b[i].val();
  return r;
 }
};
