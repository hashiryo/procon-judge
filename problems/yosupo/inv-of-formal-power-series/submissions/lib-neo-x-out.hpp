#pragma once
// 時間の内訳を見る実験。答えの配列を、測る前に確保して触っておく。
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
  b.resize(a.size());
 }

 void run() {
  const int n= int(a.size());
  typename Spectrum<convolve_internal::Auto, Z>::Area area(fps::fps_internal::length(n), 2);
  fps::fps_internal::inv_to(a.data(), n, n, b.data(), area[0], area[1]);
 }

 std::vector<i64> answer() const {
  std::vector<i64> r(b.size());
  for (size_t i= 0; i < b.size(); ++i) r[i]= b[i].val();
  return r;
 }
};
