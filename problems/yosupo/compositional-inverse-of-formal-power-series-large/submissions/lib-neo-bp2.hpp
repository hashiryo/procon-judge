#pragma once
// NeoLibrary の核の上に試作した pruned の口 (順変換と逆変換、_shared/ntt/bp2_proto.hpp) を、
// NeoLibrary compose_inv.hpp の写し (倍々の道の順変換と逆変換だけ pruned にした) で回す。
// 手元 (Apple M2 Max、SIMDe) の n = 2^17 で、素の写しの 0.93 倍。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "_shared/ntt/compose_inv_bp2.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 int n;
 std::vector<Z> a;
 std::vector<i64> out;

 explicit Solver(const std::vector<i64>& src): n(int(src.size())), a(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) a[i]= Z::raw((unsigned)src[i]);
 }

 void run() {
  const std::vector<Z> g= bp2::compose_inv2<true, false>(a, n);
  out.resize(n);
  for (int i= 0; i < n; ++i) out[i]= g[i].val();
 }

 std::vector<i64> answer() const { return out; }
};
