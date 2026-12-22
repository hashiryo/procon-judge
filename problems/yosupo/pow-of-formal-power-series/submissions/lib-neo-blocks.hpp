#pragma once
// 実験: 変換の組み方を変えて、本数と長さを減らす (_shared/ntt/fps_blocks.hpp)。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "_shared/ntt/fps_blocks.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> a, b;
 i64 k;

 Solver(const std::vector<i64>& src, i64 m): a(src.size()), k(m) {
  for (size_t i= 0; i < src.size(); ++i) a[i]= Z::raw((unsigned)src[i]);
 }

 void run() {
  const int n= int(a.size());
  if (k >= 0) b= fps_blocks::pow(a, (unsigned long long)k, n);
  else b= fps_blocks::pow(fps::inv(a, n), ~(unsigned long long)k + 1, n);  // 負の指数は逆数の k 乗
 }

 std::vector<i64> answer() const {
  std::vector<i64> r(b.size());
  for (size_t i= 0; i < b.size(); ++i) r[i]= b[i].val();
  return r;
 }
};
