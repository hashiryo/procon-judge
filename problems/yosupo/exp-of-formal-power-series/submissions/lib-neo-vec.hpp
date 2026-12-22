#pragma once
// 実験: 変換の組み方は fps.hpp のままで、添字の掛け算と割り算を 8 レーンにする (_shared/ntt/fps_blocks.hpp の vec)。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "_shared/ntt/fps_blocks.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> a, b;

 explicit Solver(const std::vector<i64>& src): a(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) a[i]= Z::raw((unsigned)src[i]);
 }

 void run() { b= fps_blocks::vec::exp(a, int(a.size())); }

 std::vector<i64> answer() const {
  std::vector<i64> r(b.size());
  for (size_t i= 0; i < b.size(); ++i) r[i]= b[i].val();
  return r;
 }
};
