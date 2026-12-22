#pragma once
// 実験: lib-neo-blocks-warm に、長さ 2^18 の積と逆変換 (葉の積は、窓を 8 個先まで作っておく形)を 64 回足したもの。差を 64 で割ると、核の 1 回あたりの値になる (_shared/ntt/leaf_mul.hpp)。
#include "neo/base/core/util/huge_heap.hpp"
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "_shared/ntt/fps_blocks.hpp"
#include "_shared/ntt/leaf_mul.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> a, b;

 explicit Solver(const std::vector<i64>& src): a(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) a[i]= Z::raw((unsigned)src[i]);
  run(), std::vector<Z>().swap(b);
 }

 void run() { b= fps_blocks::exp(a, int(a.size())), leaf_mul_exp::repeat_op<4>(1 << 18, 64); }

 std::vector<i64> answer() const {
  std::vector<i64> r(b.size());
  for (size_t i= 0; i < b.size(); ++i) r[i]= b[i].val();
  return r;
 }
};
