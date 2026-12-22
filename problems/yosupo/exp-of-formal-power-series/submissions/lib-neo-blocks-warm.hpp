#pragma once
// 実験: lib-neo-blocks と同じ計算を、huge page のヒープで 1 度済ませてから測る。
#include "neo/base/core/util/huge_heap.hpp"
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "_shared/ntt/fps_blocks.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> a, b;

 explicit Solver(const std::vector<i64>& src): a(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) a[i]= Z::raw((unsigned)src[i]);
  run(), std::vector<Z>().swap(b);
 }

 void run() { b= fps_blocks::exp(a, int(a.size())); }

 std::vector<i64> answer() const {
  std::vector<i64> r(b.size());
  for (size_t i= 0; i < b.size(); ++i) r[i]= b[i].val();
  return r;
 }
};
