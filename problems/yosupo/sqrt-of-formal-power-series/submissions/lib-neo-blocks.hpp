#pragma once
// 実験: 変換の組み方を変えて、本数と長さを減らす (_shared/ntt/fps_blocks.hpp)。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "_shared/ntt/fps_blocks.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> a, b;

 explicit Solver(const std::vector<i64>& src): a(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) a[i]= Z::raw((unsigned)src[i]);
 }

 void run() { b= fps_blocks::sqrt(a, int(a.size())); }

 std::vector<i64> answer() const {
  if (b.empty()) return {};  // 平方根が無い
  std::vector<i64> r(b.size());
  for (size_t i= 0; i < b.size(); ++i) r[i]= b[i].val();
  return r;
 }
};
