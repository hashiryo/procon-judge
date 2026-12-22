#pragma once
// lib-neo-lagrange の、[x^m] f^i をまとめて出す段を、葉の Graeffe の積で回す試作。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "_shared/ntt/leaf/compose_inv.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 int n;
 std::vector<Z> a;
 std::vector<i64> out;

 explicit Solver(const std::vector<i64>& src): n(int(src.size())), a(src.size()) {
  for (size_t i= 0; i < src.size(); ++i) a[i]= Z::raw((unsigned)src[i]);
 }

 void run() {
  const std::vector<Z> g= compose_inv_leaf(a, n);
  out.resize(n);
  for (int i= 0; i < n; ++i) out[i]= g[i].val();
 }

 std::vector<i64> answer() const { return out; }
};
