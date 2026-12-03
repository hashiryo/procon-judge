#pragma once
// 試作の口 (複数の変換をまとめる口と pruned の口、_shared/ntt/bp_proto.hpp) を、
// NeoLibrary compose.hpp の写し (段の順変換だけ pruned にした) で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "_shared/ntt/compose_bp.hpp"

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
  const std::vector<Z> r= bp::compose(f, g, n);
  out.resize(n);
  for (int i= 0; i < n; ++i) out[i]= r[i].val();
 }

 std::vector<i64> coeffs() const { return out; }
};
