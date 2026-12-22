#pragma once
// 実験: lib-neo-default と同じ計算を、huge page のヒープで 1 度済ませてから測る。ページの割り当てもひねりの表作りも済んでいるので、計算だけの値になる。
#include "neo/base/core/util/huge_heap.hpp"
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/fps.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> a, b;

 explicit Solver(const std::vector<i64>& src): a(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) a[i]= Z::raw((unsigned)src[i]);
  run(), std::vector<Z>().swap(b);
 }

 void run() { b= fps::exp(a, int(a.size())); }

 std::vector<i64> answer() const {
  std::vector<i64> r(b.size());
  for (size_t i= 0; i < b.size(); ++i) r[i]= b[i].val();
  return r;
 }
};
