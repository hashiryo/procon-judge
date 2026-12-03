#pragma once
// 試作の口 (複数の変換をまとめる口と pruned の口、_shared/ntt/bp_proto.hpp) を、
// NeoLibrary compose_inv.hpp の写し (P と Q の順変換を、まとめた pruned の 1 回にした) で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "_shared/ntt/compose_inv_bp.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 int n;
 std::vector<Z> a;
 std::vector<i64> out;

 explicit Solver(const std::vector<i64>& src): n(int(src.size())), a(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) a[i]= Z::raw((unsigned)src[i]);
 }

 void run() {
  const std::vector<Z> g= bp::compose_inv(a, n);
  out.resize(n);
  for (int i= 0; i < n; ++i) out[i]= g[i].val();
 }

 std::vector<i64> answer() const { return out; }
};
