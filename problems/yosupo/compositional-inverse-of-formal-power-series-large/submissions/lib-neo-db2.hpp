#pragma once
// 段の作業の領域を 1 本にして 0 埋めを減らした合成の逆 (実験版 2、problems/_shared/compose/db2_compose_inv.hpp)。
// 既定の核で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "_shared/compose/db2_compose_inv.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 int n;
 std::vector<Z> a;
 std::vector<i64> out;

 explicit Solver(const std::vector<i64>& src): n(int(src.size())), a(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) a[i]= Z::raw((unsigned)src[i]);
 }

 void run() {
  const std::vector<Z> g= db2_compose_inv(a, n);
  out.resize(n);
  for (int i= 0; i < n; ++i) out[i]= g[i].val();
 }

 std::vector<i64> answer() const { return out; }
};
