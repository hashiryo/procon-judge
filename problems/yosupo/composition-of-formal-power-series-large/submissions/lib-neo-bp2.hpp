#pragma once
// NeoLibrary の核の上に試作した pruned の口 (順変換と逆変換、_shared/ntt/bp2_proto.hpp) を、
// NeoLibrary compose.hpp の写し (倍々の道の順変換と逆変換だけ pruned にした) で回す。
// 手元 (Apple M2 Max、SIMDe) の n = 2^17 で、素の写しの 0.96 倍。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "_shared/ntt/compose_bp2.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 int n;
 std::vector<Z> f, g;
 std::vector<i64> out;

 Solver(const std::vector<i64>& a, const std::vector<i64>& b): n(int(a.size())), f(a.size()), g(b.size()) {
  for (size_t i= 0; i < a.size(); ++i) f[i]= Z::raw((unsigned)a[i]);
  for (size_t i= 0; i < b.size(); ++i) g[i]= Z::raw((unsigned)b[i]);
 }

 void run() {
  const std::vector<Z> r= bp2::compose2<true, false>(f, g, n);
  out.resize(n);
  for (int i= 0; i < n; ++i) out[i]= r[i].val();
 }

 std::vector<i64> coeffs() const { return out; }
};
